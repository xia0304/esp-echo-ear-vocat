"""ESP-IDF environment wrapper for Windows (Git Bash / MSys compatible).

Solves the following issues:
1. MSYSTEM env var triggers ESP-IDF's MSys/Mingw rejection
2. Missing tool paths (cmake, ninja, git) on PATH
3. GBK encoding errors on Chinese Windows systems
4. ESP-IDF Python venv not properly activated

Usage:
    py -3.10 scripts/esp_idf_run.py <idf.py args>
    py -3.10 scripts/esp_idf_run.py merge-bin
    py -3.10 scripts/esp_idf_run.py build
    py -3.10 scripts/esp_idf_run.py set-target esp32s3
"""

import json
import os
import subprocess
import sys
from pathlib import Path


def find_espressif_dir() -> Path:
    """Auto-detect ESP-IDF tools installation directory."""
    # Check multiple esp_idf.json locations
    config_locations = [
        Path.home() / ".espressif" / "esp_idf.json",
        Path("D:/Espressif/esp_idf.json"),
        Path("C:/Espressif/esp_idf.json"),
    ]
    for config_path in config_locations:
        if not config_path.exists():
            continue
        with config_path.open() as f:
            cfg = json.load(f)
        tools_path = cfg.get("idfToolsPath", "")
        if tools_path:
            p = Path(tools_path)
            if p.exists() and (p / "frameworks").exists():
                return p

    # Fallback: common locations with frameworks directory
    candidates = [
        Path("D:/Espressif"),
        Path("C:/Espressif"),
        Path("C:/Users") / os.environ.get("USERNAME", "") / ".espressif",
    ]
    for c in candidates:
        if c.exists() and (c / "frameworks").exists():
            return c

    print("ERROR: Cannot find ESP-IDF tools directory", file=sys.stderr)
    sys.exit(1)


def find_idf_framework(espressif_dir: Path) -> Path:
    """Find the ESP-IDF framework directory."""
    frameworks_dir = espressif_dir / "frameworks"
    if frameworks_dir.exists():
        versions = sorted(frameworks_dir.iterdir(), reverse=True)
        for v in versions:
            if v.is_dir() and v.name.startswith("esp-idf-v"):
                if (v / "tools" / "idf.py").exists():
                    return v

    # Fallback: check IDF_PATH env
    idf_path = os.environ.get("IDF_PATH", "")
    if idf_path:
        p = Path(idf_path)
        if (p / "tools" / "idf.py").exists():
            return p

    print("ERROR: Cannot find ESP-IDF framework", file=sys.stderr)
    sys.exit(1)


def find_python_env(espressif_dir: Path, idf_framework: Path) -> Path:
    """Find the ESP-IDF Python virtual environment."""
    python_env_dir = espressif_dir / "python_env"
    if python_env_dir.exists():
        # Find the matching venv (e.g., idf5.5_py3.11_env)
        for env_dir in sorted(python_env_dir.iterdir(), reverse=True):
            python_exe = env_dir / "Scripts" / "python.exe"
            if python_exe.exists():
                return env_dir

    print("ERROR: Cannot find ESP-IDF Python environment", file=sys.stderr)
    sys.exit(1)


def find_tool(espressif_dir: Path, tool_name: str) -> Path:
    """Find the latest version of a tool."""
    tool_dir = espressif_dir / "tools" / tool_name
    if tool_dir.exists():
        versions = sorted(tool_dir.iterdir(), reverse=True)
        for v in versions:
            if v.is_dir():
                return v
    return None


def setup_environment():
    """Set up the environment for ESP-IDF."""
    espressif_dir = find_espressif_dir()
    idf_framework = find_idf_framework(espressif_dir)
    python_env = find_python_env(espressif_dir, idf_framework)

    # Critical: remove MSYSTEM to avoid MSys/Mingw rejection
    os.environ.pop("MSYSTEM", None)

    # Fix encoding issues on Chinese Windows
    os.environ["PYTHONIOENCODING"] = "utf-8"

    # Set IDF paths
    os.environ["IDF_PATH"] = str(idf_framework)
    os.environ["IDF_PYTHON_ENV_PATH"] = str(python_env)

    # Add tools to PATH
    tool_dirs = []
    for tool_name in ["cmake", "ninja", "idf-git"]:
        tool_path = find_tool(espressif_dir, tool_name)
        if tool_path:
            # cmake has bin/ subdirectory
            if tool_name == "cmake":
                bin_path = tool_path / "bin"
                if bin_path.exists():
                    tool_dirs.append(str(bin_path))
            else:
                tool_dirs.append(str(tool_path))

    if tool_dirs:
        os.environ["PATH"] = ";".join(tool_dirs) + ";" + os.environ.get("PATH", "")

    python_exe = str(python_env / "Scripts" / "python.exe")
    idf_py = str(idf_framework / "tools" / "idf.py")

    return python_exe, idf_py


def main():
    if len(sys.argv) < 2:
        print("Usage: py -3.10 scripts/esp_idf_run.py <idf.py args>")
        print("Examples:")
        print("  py -3.10 scripts/esp_idf_run.py build")
        print("  py -3.10 scripts/esp_idf_run.py merge-bin")
        print("  py -3.10 scripts/esp_idf_run.py set-target esp32s3")
        print("  py -3.10 scripts/esp_idf_run.py flash")
        sys.exit(1)

    python_exe, idf_py = setup_environment()

    cmd = [python_exe, idf_py] + sys.argv[1:]
    result = subprocess.run(cmd, cwd=str(Path.cwd()), env=os.environ)
    sys.exit(result.returncode)


if __name__ == "__main__":
    main()
