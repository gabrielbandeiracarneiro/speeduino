# -*- mode: python ; coding: utf-8 -*-


a = Analysis(
    ['D:/speeduino/speeduino_diagnostics/main.py'],
    pathex=[],
    binaries=[],
    datas=[('D:/speeduino/speeduino_diagnostics/speeduino_protocol.py', '.')],
    hiddenimports=['crcmod', 'pyqtgraph', 'PyQt6', 'serial', 'numpy'],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=[],
    noarchive=False,
    optimize=0,
)
pyz = PYZ(a.pure)

exe = EXE(
    pyz,
    a.scripts,
    a.binaries,
    a.datas,
    [],
    name='SpeeduinoDiagnostics',
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=True,
    upx_exclude=[],
    runtime_tmpdir=None,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)
