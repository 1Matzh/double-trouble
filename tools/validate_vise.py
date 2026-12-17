"""Extend the VISE strict checker with the 0.6.2 four-argument store signature."""
from pathlib import Path
import importlib.util
import sys

sdk = Path(".dev/VISE-HEAD")
source = sdk / "scripts/validate-luau-scripts.py"
sys.path.insert(0, str(source.parent))
spec = importlib.util.spec_from_file_location("visecheck",source)
check = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = check
spec.loader.exec_module(check)
name = "VISE::_GIVE_ITEM_TO_PED"
signature = "h,u32,i32,i32->i32"
if f'"{name}", "{signature}"' not in (sdk / "docs/luau-cookbook.md").read_text(encoding="utf8"):
    raise RuntimeError("Check the VISE API before building")
check.VISE_BUILTIN_NATIVES.setdefault(name, signature)
raise SystemExit(check.main())
