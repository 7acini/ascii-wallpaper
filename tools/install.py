#!/usr/bin/env python3
"""Per-user, versioned installation. No network access or elevated privileges."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

SERVICE = 'ascii-wallpapers.service'
LEGACY_IDS = ['org.ascii.blackhole.genesis', 'org.ascii.blackhole.art', 'org.ascii.blackhole']

def digest(path):
    value = hashlib.sha256()
    for file in sorted(path.rglob('*')):
        if file.is_file():
            value.update(str(file.relative_to(path)).encode()); value.update(file.read_bytes())
    return value.hexdigest()

class Installer:
    def __init__(self, root, prefix=None, run=None):
        self.source = Path(root).resolve()
        self.home = Path.home()
        self.prefix = Path(prefix or self.home / '.local').resolve()
        self.base = self.prefix / 'lib/ascii-wallpapers'
        self.config = Path(os.environ.get('XDG_CONFIG_HOME', self.home / '.config'))
        self.data = Path(os.environ.get('XDG_DATA_HOME', self.home / '.local/share'))
        self.unit = self.config / 'systemd/user' / SERVICE
        self.journal = self.config / 'AsciiWallpapers/ascii-wallpapers/desktop-restore.json'
        self.manifest = self.base / 'installation.json'
        self.run = run or self.command

    @staticmethod
    def command(args, check=True):
        result = subprocess.run([str(x) for x in args], text=True, capture_output=True)
        if check and result.returncode:
            raise RuntimeError(f"{' '.join(map(str, args))}: {result.stderr or result.stdout}")
        return result

    def systemctl(self, *args, check=True):
        return self.run(['systemctl', '--user', *args], check=check)

    def state(self):
        return (self.systemctl('is-active', '--quiet', SERVICE, check=False).returncode == 0,
                self.systemctl('is-enabled', '--quiet', SERVICE, check=False).returncode == 0)

    def package(self, action, value, check=True):
        return self.run(['kpackagetool6', '--type', 'Plasma/Wallpaper', action, value], check=check)

    def restore(self, binary, original_journal):
        # Older controllers could remove the journal without checking per-desktop
        # restoration. Re-confirm using the new recovery engine and saved record.
        if original_journal is not None:
            self.journal.parent.mkdir(parents=True, exist_ok=True)
            temporary = self.journal.with_suffix('.install-tmp')
            temporary.write_bytes(original_journal); temporary.replace(self.journal)
        self.run([binary, '--restore-desktop'])
        if self.journal.exists():
            raise RuntimeError(f'Recovery is still pending: {self.journal}. No plugin will be removed.')

    def backup(self):
        self.base.mkdir(parents=True, exist_ok=True)
        backup = Path(tempfile.mkdtemp(prefix='.recovery-', dir=self.base))
        if self.unit.exists(): shutil.copy2(self.unit, backup / SERVICE)
        if self.manifest.exists(): shutil.copy2(self.manifest, backup / 'installation.json')
        if self.journal.exists(): shutil.copy2(self.journal, backup / 'desktop-restore.json')
        stable = self.base / 'ascii-wallpapers'
        if stable.is_file() and not stable.is_symlink(): shutil.copy2(stable, backup / 'legacy-executable')
        return backup

    def current_manifest(self):
        return json.loads(self.manifest.read_text()) if self.manifest.exists() else {}

    def install(self, build, autostart=None):
        build = Path(build).resolve()
        metadata = json.loads((build / 'distribution.json').read_text())
        binary = build / ('bin/ascii-wallpapers' if (build / 'bin/ascii-wallpapers').exists() else 'ascii-wallpapers')
        package = build / 'plasma'
        package_meta = json.loads((package / 'metadata.json').read_text())['KPlugin']
        info = json.loads(self.run([binary, '--installation-info']).stdout)
        for key in ('version', 'pluginId'):
            if info[key] != metadata[key]: raise RuntimeError('Executable/distribution version mismatch.')
        if package_meta['Version'] != info['version'] or package_meta['Id'] != info['pluginId']:
            raise RuntimeError('Executable/Plasma package version mismatch.')
        version, plugin_id = info['version'], info['pluginId']
        if not version or any(c not in '0123456789.' for c in version): raise RuntimeError('Invalid version.')
        slot = self.base / version
        signature = digest(package) + hashlib.sha256(binary.read_bytes()).hexdigest()
        old = self.current_manifest()
        if slot.exists():
            slot_info = json.loads((slot / 'distribution.json').read_text())
            if slot_info.get('signature') != signature:
                raise RuntimeError('Version already installed with different bytes. Bump VERSION for changed native code; releases are immutable.')
        active, enabled = self.state()
        backup = self.backup()
        journal = self.journal.read_bytes() if self.journal.exists() else None
        original_current = os.readlink(self.base / 'current') if (self.base / 'current').is_symlink() else None
        stage = Path(tempfile.mkdtemp(prefix='.staging-', dir=self.base))
        (stage / 'bin').mkdir(); shutil.copy2(binary, stage / 'bin/ascii-wallpapers')
        shutil.copytree(package, stage / 'plasma')
        for name in ('presets',):
            if (self.source / name).exists(): shutil.copytree(self.source / name, stage / name)
        metadata['signature'] = signature
        (stage / 'distribution.json').write_text(json.dumps(metadata, indent=2))
        old_ids = set(LEGACY_IDS + ([old['pluginId']] if old else [])) - {plugin_id}
        saved_packages = {}
        for identity in old_ids | {plugin_id}:
            path = self.data / 'plasma/wallpapers' / identity
            if path.is_dir():
                shutil.copytree(path, backup / identity); saved_packages[identity] = backup / identity
        committed = False
        try:
            if active: self.systemctl('stop', SERVICE)
            self.restore(stage / 'bin/ascii-wallpapers', journal)
            exists = self.package('--show', plugin_id, check=False).returncode == 0
            self.package('--upgrade' if exists else '--install', stage / 'plasma')
            for identity in sorted(old_ids):
                if self.package('--show', identity, check=False).returncode == 0: self.package('--remove', identity)
            if slot.exists(): shutil.rmtree(stage)
            else: stage.replace(slot)
            current_tmp = self.base / '.current-new'
            current_tmp.unlink(missing_ok=True);current_tmp.symlink_to(version);current_tmp.replace(self.base / 'current')
            stable = self.base / 'ascii-wallpapers'
            link = self.base / '.launcher-new';link.unlink(missing_ok=True);link.symlink_to('current/bin/ascii-wallpapers');link.replace(stable)
            text = (self.source / 'packaging' / SERVICE).read_text()
            executable = str(stable).replace('%', '%%').replace('\\', '\\\\').replace('"', '\\"')
            text = text.replace('ExecStart=%h/.local/lib/ascii-wallpapers/ascii-wallpapers --service', f'ExecStart="{executable}" --service')
            self.unit.parent.mkdir(parents=True, exist_ok=True);self.unit.write_text(text)
            self.run(['systemd-analyze', '--user', 'verify', self.unit])
            self.systemctl('daemon-reload')
            selected = enabled if autostart is None else autostart
            if selected: self.systemctl('enable', '--now', SERVICE)
            else:
                self.systemctl('disable', SERVICE)
                if active and autostart is None: self.systemctl('start', SERVICE)
            result = {'version': version, 'pluginId': plugin_id, 'slot': str(slot), 'autostart': selected}
            temp_manifest = self.manifest.with_suffix('.tmp');temp_manifest.write_text(json.dumps(result, indent=2));temp_manifest.replace(self.manifest)
            committed = True
            print(f'Installed {version}: {stable}\nAutostart: {selected}\nRecovery copy: {backup}')
        except Exception:
            # Recovery failure is a hard barrier: retain the journal, binaries and
            # all old packages. Later errors roll disk state back as a unit.
            self.systemctl('stop', SERVICE, check=False)
            if original_current:
                link = self.base / '.rollback-current';link.unlink(missing_ok=True);link.symlink_to(original_current);link.replace(self.base / 'current')
            elif (self.base / 'current').is_symlink(): (self.base / 'current').unlink()
            if not old and not (backup / 'legacy-executable').exists():
                (self.base / 'ascii-wallpapers').unlink(missing_ok=True)
            if (backup / 'legacy-executable').exists(): shutil.copy2(backup / 'legacy-executable', self.base / 'ascii-wallpapers.rollback');os.replace(self.base / 'ascii-wallpapers.rollback', self.base / 'ascii-wallpapers')
            if (backup / SERVICE).exists(): shutil.copy2(backup / SERVICE, self.unit)
            else: self.unit.unlink(missing_ok=True)
            for identity, saved in saved_packages.items():
                # Never remove a newly installed/possibly active package on failure.
                if not (self.data / 'plasma/wallpapers' / identity).exists(): self.package('--install', saved, check=False)
            if (backup / 'installation.json').exists(): shutil.copy2(backup / 'installation.json', self.manifest)
            else: self.manifest.unlink(missing_ok=True)
            self.systemctl('daemon-reload', check=False)
            self.systemctl('enable' if enabled else 'disable', SERVICE, check=False)
            if active and not self.journal.exists(): self.systemctl('start', SERVICE, check=False)
            recovery_binary = slot / 'bin/ascii-wallpapers' if slot.exists() else stage / 'bin/ascii-wallpapers'
            print(f'Installation failed. Recovery data retained in {backup}. Recovery executable: {recovery_binary}', file=sys.stderr)
            raise
        return committed

    def uninstall(self):
        old = self.current_manifest()
        binary = self.base / 'ascii-wallpapers'
        if not old or not binary.exists(): raise RuntimeError('No managed installation found. Keep legacy files until recovery is completed manually.')
        active, _ = self.state(); backup = self.backup()
        journal = self.journal.read_bytes() if self.journal.exists() else None
        if active: self.systemctl('stop', SERVICE)
        self.restore(binary, journal)  # Nonzero/pending => preserve all installed files.
        for identity in sorted(set([old['pluginId'], *LEGACY_IDS])):
            if self.package('--show', identity, check=False).returncode == 0: self.package('--remove', identity)
        self.systemctl('disable', SERVICE); self.unit.unlink(missing_ok=True);self.systemctl('daemon-reload')
        for link in ('ascii-wallpapers', 'current'): (self.base / link).unlink(missing_ok=True)
        # Remove installed version slots only after the desktop is confirmed restored.
        for slot in self.base.iterdir():
            if slot.is_dir() and (slot / 'distribution.json').is_file():
                shutil.rmtree(slot)
        # Preferences and recovery backups are deliberately retained.
        self.manifest.unlink(missing_ok=True)
        print(f'Uninstalled. Preferences and recovery copies retained. Backup: {backup}')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['install', 'uninstall'])
    parser.add_argument('--build-dir')
    parser.add_argument('--prefix')
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--autostart', dest='autostart', action='store_true')
    group.add_argument('--no-autostart', dest='autostart', action='store_false')
    parser.set_defaults(autostart=None)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    try:
        installer = Installer(root, args.prefix)
        if args.action == 'install': installer.install(args.build_dir or (root if (root / 'distribution.json').exists() else root / 'build'), args.autostart)
        else: installer.uninstall()
    except Exception as error:
        print(str(error), file=sys.stderr);return 1
    return 0

if __name__ == '__main__': sys.exit(main())
