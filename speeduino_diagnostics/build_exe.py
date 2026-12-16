#!/usr/bin/env python3
"""
Build script for creating Windows executable using PyInstaller
"""

import os
import sys
import subprocess
import shutil

def build_executable():
    """Build the executable"""
    script_dir = os.path.dirname(os.path.abspath(__file__))
    main_script = os.path.join(script_dir, 'main.py')
    
    # PyInstaller options
    opts = [
        sys.executable, '-m', 'pyinstaller',
        '--onefile',                    # Single executable file
        '--windowed',                   # No console window (GUI app)
        '--name', 'SpeeduinoDiagnostics',
        '--icon', 'NONE',               # No icon for now
        '--add-data', f'{script_dir}/speeduino_protocol.py;.',
        '--hidden-import', 'crcmod',
        '--hidden-import', 'pyqtgraph',
        '--hidden-import', 'PyQt6',
        '--hidden-import', 'serial',
        '--hidden-import', 'numpy',
        '--clean',
        '--noconfirm',
        main_script
    ]
    
    print("Building executable...")
    print(f"Command: {' '.join(opts)}")
    
    try:
        result = subprocess.run(opts, cwd=script_dir, check=True)
        print("\nBuild successful!")
        print(f"Executable located at: {script_dir}/dist/SpeeduinoDiagnostics.exe")
        return True
    except subprocess.CalledProcessError as e:
        print(f"\nBuild failed with exit code {e.returncode}")
        return False
    except FileNotFoundError:
        print("PyInstaller not found. Install with: pip install pyinstaller")
        return False

def clean_build():
    """Clean build artifacts"""
    script_dir = os.path.dirname(os.path.abspath(__file__))
    for folder in ['build', 'dist', '__pycache__']:
        path = os.path.join(script_dir, folder)
        if os.path.exists(path):
            shutil.rmtree(path)
            print(f"Removed {path}")
    
    # Remove .spec file
    spec_file = os.path.join(script_dir, 'SpeeduinoDiagnostics.spec')
    if os.path.exists(spec_file):
        os.remove(spec_file)
        print(f"Removed {spec_file}")

if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description='Build Speeduino Diagnostics executable')
    parser.add_argument('--clean', action='store_true', help='Clean build artifacts')
    args = parser.parse_args()
    
    if args.clean:
        clean_build()
    else:
        build_executable()