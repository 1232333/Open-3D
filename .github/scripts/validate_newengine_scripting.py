#!/usr/bin/env python3
"""Fast structural checks for the NewEngineScripting O3DE Gem."""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
GEM = ROOT / "Gems" / "NewEngineScripting"
CODE = GEM / "Code"
manifest = GEM / "gem.json"
files_cmake = CODE / "newenginescripting_shared_files.cmake"

errors = []

try:
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    if metadata.get("gem_name") != "NewEngineScripting":
        errors.append("gem.json: gem_name must be NewEngineScripting")
except Exception as exc:
    errors.append(f"gem.json: invalid JSON ({exc})")

try:
    content = files_cmake.read_text(encoding="utf-8")
    match = re.search(r"set\(FILES(.*?)\)", content, re.S)
    if not match:
        raise ValueError("missing set(FILES ...) block")
    listed = {
        line.strip()
        for line in match.group(1).splitlines()
        if line.strip() and not line.strip().startswith("#")
    }
    for relative in sorted(listed):
        if not (CODE / relative).is_file():
            errors.append(f"CMake lists missing file: Code/{relative}")

    actual = set()
    for folder in (CODE / "Source", CODE / "Include"):
        if folder.exists():
            for path in folder.rglob("*"):
                if path.is_file() and path.suffix in {".cpp", ".h", ".hpp"}:
                    actual.add(path.relative_to(CODE).as_posix())
    for relative in sorted(actual - listed):
        errors.append(f"Source file is not registered in FILES: Code/{relative}")

    expected_runtime_sources = {
        "Source/Runtime/LuaScriptRuntime.cpp",
        "Source/Runtime/ScriptCanvasRuntime.cpp",
        "Source/Runtime/CSharpScriptRuntime.cpp",
        "Source/Api/CoreGameplayApiModule.cpp",
    }
    for relative in sorted(expected_runtime_sources - listed):
        errors.append(f"Required runtime source is not registered: Code/{relative}")

    cmake = (CODE / "CMakeLists.txt").read_text(encoding="utf-8")
    if "Gem::ScriptCanvas" not in cmake:
        errors.append("Code/CMakeLists.txt: missing Gem::ScriptCanvas dependency")

    managed = GEM / "Managed" / "NewEngine.ManagedRuntime"
    project = managed / "NewEngine.ManagedRuntime.csproj"
    contract = managed / "ScriptContract.cs"
    if not project.is_file():
        errors.append("Managed: missing NativeAOT project file")
    else:
        project_text = project.read_text(encoding="utf-8")
        if "<PublishAot>true</PublishAot>" not in project_text:
            errors.append("Managed project: PublishAot must be enabled")
        if "<NativeLib>Shared</NativeLib>" not in project_text:
            errors.append("Managed project: NativeLib must be Shared")
    if not contract.is_file():
        errors.append("Managed: missing ScriptContract.cs")
    else:
        contract_text = contract.read_text(encoding="utf-8")
        for export in (
            "NewEngineScript_Create",
            "NewEngineScript_Start",
            "NewEngineScript_Activate",
            "NewEngineScript_Deactivate",
            "NewEngineScript_Update",
            "NewEngineScript_FixedUpdate",
            "NewEngineScript_Destroy",
        ):
            if export not in contract_text:
                errors.append(f"Managed ABI export missing: {export}")
except Exception as exc:
    errors.append(f"newenginescripting_shared_files.cmake: {exc}")

if errors:
    print("NewEngineScripting validation FAILED:")
    for error in errors:
        print(f" - {error}")
    sys.exit(1)

print(f"NewEngineScripting structure OK: {len(listed)} registered files.")
print("Note: this is a structural check, not a C++ compilation.")
