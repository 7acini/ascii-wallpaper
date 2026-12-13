"""Installer transactions with controlled systemctl/KPackage/recovery responses."""
import importlib.util
import json
import os
from pathlib import Path
import shutil
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('ascii_installer', ROOT / 'tools/install.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class InstallTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='ascii installer ')
        self.addCleanup(self.tmp.cleanup)
        self.home = Path(self.tmp.name)
        self.environment = patch.dict(os.environ, {'HOME': str(self.home), 'XDG_CONFIG_HOME': str(self.home / 'config'), 'XDG_DATA_HOME': str(self.home / 'data')})
        self.environment.start();self.addCleanup(self.environment.stop)
        self.build = self.home / 'build'
        self.build.mkdir()
        self.active = self.enabled = self.fail_restore = self.fail_remove = self.fail_verify = False
        self.packages = set();self.calls = []
        self.prepare('0.4.0')
        self.installer = module.Installer(ROOT, self.home / 'prefix with spaces', run=self.run_command)

    def prepare(self, version):
        self.version = version
        self.identity = 'org.ascii.wallpapers.v' + version.replace('.', '_')
        (self.build / 'distribution.json').write_text(json.dumps({'version': version, 'pluginId': self.identity}))
        (self.build / 'plasma').mkdir(exist_ok=True)
        (self.build / 'plasma/metadata.json').write_text(json.dumps({'KPlugin': {'Version': version, 'Id': self.identity}}))
        (self.build / 'ascii-wallpapers').write_bytes(b'controlled binary')

    def run_command(self, args, check=True):
        args = [str(x) for x in args];self.calls.append(args)
        result = SimpleNamespace(returncode=0, stdout='', stderr='')
        name = Path(args[0]).name
        if name == 'systemctl':
            if 'is-active' in args: result.returncode = 0 if self.active else 3
            elif 'is-enabled' in args: result.returncode = 0 if self.enabled else 1
            elif 'stop' in args: self.active = False
            elif 'disable' in args: self.enabled = False
            elif 'enable' in args: self.enabled = self.active = True
            elif 'start' in args: self.active = True
        elif name == 'kpackagetool6':
            action, value = args[-2:]
            if action == '--show': result.returncode = 0 if value in self.packages else 1
            elif action == '--remove':
                if self.fail_remove: raise RuntimeError('controlled remove failure')
                self.packages.discard(value)
                target = self.home / 'data/plasma/wallpapers' / value
                if target.exists(): shutil.rmtree(target)
            else:
                source = Path(value);identity = json.loads((source / 'metadata.json').read_text())['KPlugin']['Id']
                self.packages.add(identity)
                target = self.home / 'data/plasma/wallpapers' / identity
                if target.exists(): shutil.rmtree(target)
                shutil.copytree(source, target)
        elif name == 'systemd-analyze' and self.fail_verify:
            raise RuntimeError('controlled unit verification failure')
        elif name == 'ascii-wallpapers':
            if '--installation-info' in args:
                result.stdout = json.dumps({'version': self.version, 'pluginId': self.identity})
            elif '--restore-desktop' in args:
                if self.fail_restore: raise RuntimeError('controlled partial desktop recovery')
                self.installer.journal.unlink(missing_ok=True)
        if check and result.returncode: raise RuntimeError('controlled command failure')
        return result

    def add_journal(self):
        self.installer.journal.parent.mkdir(parents=True, exist_ok=True)
        self.installer.journal.write_text('[{"id":1,"plugin":"org.kde.image"}]')

    def test_late_failure_rolls_back_new_install_links_and_unit(self):
        self.fail_verify = True
        with self.assertRaises(RuntimeError): self.installer.install(self.build)
        self.assertFalse(self.installer.unit.exists())
        self.assertFalse(self.installer.manifest.exists())
        self.assertFalse((self.installer.base / 'current').is_symlink())
        self.assertFalse((self.installer.base / 'ascii-wallpapers').is_symlink())
        self.assertTrue((self.installer.base / self.version / 'bin/ascii-wallpapers').exists())

    def test_default_install_does_not_enable_autostart(self):
        self.installer.install(self.build)
        self.assertFalse(self.active);self.assertFalse(self.enabled)
        self.assertTrue((self.installer.base / 'ascii-wallpapers').is_file())
        self.assertIn(self.identity, self.packages)

    def test_opt_in_upgrade_and_reinstall(self):
        self.installer.install(self.build, True)
        self.assertTrue(self.active and self.enabled)
        self.installer.install(self.build)
        old = self.identity
        self.prepare('0.4.1');self.installer.install(self.build)
        self.assertNotIn(old, self.packages);self.assertIn(self.identity, self.packages)
        self.assertEqual(self.installer.current_manifest()['version'], '0.4.1')
        self.assertTrue(self.enabled)

    def test_explicit_opt_out(self):
        self.installer.install(self.build, True)
        self.installer.install(self.build, False)
        self.assertFalse(self.enabled);self.assertFalse(self.active)

    def test_mixed_versions_rejected_before_changes(self):
        (self.build / 'plasma/metadata.json').write_text(json.dumps({'KPlugin': {'Version': '0.3.0', 'Id': 'old'}}))
        with self.assertRaises(RuntimeError): self.installer.install(self.build)
        self.assertFalse(any('stop' in call for call in self.calls))
        self.assertFalse(self.installer.manifest.exists())

    def test_changed_native_bytes_require_version_bump(self):
        self.installer.install(self.build, True)
        (self.build / 'ascii-wallpapers').write_bytes(b'different native ABI')
        self.calls.clear()
        with self.assertRaises(RuntimeError): self.installer.install(self.build)
        self.assertTrue(self.active);self.assertFalse(any('stop' in call for call in self.calls))

    def test_uninstall_keeps_files_on_failed_recovery(self):
        self.installer.install(self.build, True);self.add_journal();self.fail_restore = True;self.calls.clear()
        with self.assertRaises(RuntimeError): self.installer.uninstall()
        self.assertTrue(self.installer.journal.exists());self.assertTrue(self.installer.manifest.exists())
        self.assertTrue((self.installer.base / 'ascii-wallpapers').is_file());self.assertIn(self.identity, self.packages)
        self.assertFalse(any('--remove' in call for call in self.calls))

    def test_upgrade_keeps_old_files_on_failed_recovery(self):
        self.installer.install(self.build, True);self.add_journal();self.prepare('0.4.1');self.fail_restore = True
        with self.assertRaises(RuntimeError): self.installer.install(self.build)
        self.assertEqual(self.installer.current_manifest()['version'], '0.4.0')
        self.assertTrue(self.installer.journal.exists())
        self.assertIn('org.ascii.wallpapers.v0_4_0', self.packages)
        self.assertTrue((self.installer.base / 'current/bin/ascii-wallpapers').exists())

    def test_failed_package_removal_preserves_managed_installation(self):
        self.installer.install(self.build);self.fail_remove = True
        with self.assertRaises(RuntimeError): self.installer.uninstall()
        self.assertTrue(self.installer.manifest.exists());self.assertTrue((self.installer.base / 'ascii-wallpapers').exists())

    def test_uninstall_removes_runtime_and_preserves_preferences(self):
        self.installer.install(self.build, True)
        config = self.home / 'config/AsciiWallpapers/ascii-wallpapers.conf';config.parent.mkdir(parents=True, exist_ok=True);config.write_text('my preferences')
        self.installer.uninstall()
        self.assertFalse((self.installer.base / 'ascii-wallpapers').exists());self.assertFalse((self.installer.base / self.version).exists())
        self.assertFalse(self.installer.unit.exists());self.assertFalse(self.enabled)
        self.assertEqual(config.read_text(), 'my preferences')
        self.assertNotIn(self.identity, self.packages)

if __name__ == '__main__': unittest.main()
