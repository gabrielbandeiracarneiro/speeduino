#!/usr/bin/env python3
"""
Launcher script for Speeduino Diagnostics & High-Speed Logger

This script sets up the environment and launches the main application.
"""

import sys
import os
import subprocess

def check_dependencies():
    """Check if required packages are installed"""
    required = ['serial', 'pyqtgraph', 'PyQt6', 'numpy', 'crcmod']
    missing = []
    
    for pkg in required:
        try:
            __import__(pkg)
        except ImportError:
            missing.append(pkg)
    
    return missing

def install_dependencies():
    """Install missing dependencies via pip"""
    requirements_file = os.path.join(os.path.dirname(__file__), 'requirements.txt')
    if os.path.exists(requirements_file):
        print("Installing dependencies...")
        subprocess.check_call([sys.executable, '-m', 'pip', 'install', '-r', requirements_file])
    else:
        print("requirements.txt not found!")

def main():
    """Main launcher"""
    # Add current directory to Python path
    script_dir = os.path.dirname(os.path.abspath(__file__))
    sys.path.insert(0, script_dir)
    
    # Check dependencies
    missing = check_dependencies()
    if missing:
        print(f"Missing dependencies: {', '.join(missing)}")
        response = input("Install missing dependencies? (y/n): ")
        if response.lower() == 'y':
            install_dependencies()
        else:
            print("Cannot run without dependencies. Exiting.")
            return 1
    
    # Import and run main application
    try:
        from main import main as app_main
        return app_main()
    except Exception as e:
        print(f"Error starting application: {e}")
        import traceback
        traceback.print_exc()
        return 1

if __name__ == "__main__":
    sys.exit(main())