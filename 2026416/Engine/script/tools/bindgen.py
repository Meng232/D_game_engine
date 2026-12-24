#!/usr/bin/env python3
"""
绑定生成脚本：递归遍历目录下所有 .h/.hpp，提取 struct 的 public 方法，生成 bindings_auto.inc。

用法:
  python script/tools/bindgen.py [文件夹路径]
  python script/tools/bindgen.py startup/src/components

若不传路径，则读取 script/tools/bindgen.yaml 中的 scan_dirs。
只处理 struct 定义的组件，忽略 class。
"""
from __future__ import annotations

import os
import re
import sys
from pathlib import Path
from typing import Any

try:
    import yaml
except ImportError:
    yaml = None

SCRIPT_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = SCRIPT_DIR.parent.parent
OUTPUT_FILE = SCRIPT_DIR.parent / "src" / "bindings_auto.inc"

# 已知组件的参数签名：方法名 -> (参数类型列表, 返回类型)
SIG_MAP: dict[str, dict[str, tuple[list[str], str]]] = {
    "AnimationState": {
        "setTime": (["float"], "void"),
        "setClipIndex": (["u32"], "void"),
        "setClipByName": (["string"], "void"),
        "setCrossfadeDuration": (["float"], "void"),
    },
    "Position": {
        "setPosition": (["float", "float", "float"], "void"),
        "getPosition": ([], "vec3"),
        "addPosition": (["float"], "void"),
    },
    "Rotation": {
        "setRotation": (["float"], "void"),
        "addRotation": (["float"], "void"),
        "getRotation": ([], "vec3"),
        "LookAt": (["vec3", "vec3"], "void"),
    },
    "DirectionalLight": {
        "setColor": (["vec3"], "void"),
        "setDir": (["vec3"], "void"),
        "setIntensity": (["float"], "void"),
        "setShadowEnabled": (["bool"], "void"),
    },
}

# 非 ECS 组件的 struct，跳过不生成
SKIP_STRUCTS = {"Vbo", "PointsMesh", "RenderSucceed", "VboInfo", "Scale", "Name", "Material", "Uniforms", "ShaderMaterial", "MeshPath"}


def load_config() -> dict[str, Any]:
    config_path = SCRIPT_DIR / "bindgen.yaml"
    if not config_path.exists():
        return {"scan_dirs": []}
    if yaml is None:
        return {"scan_dirs": []}
    with open(config_path, encoding="utf-8") as f:
        cfg = yaml.safe_load(f) or {}
    return {"scan_dirs": cfg.get("scan_dirs", [])}


def collect_header_paths(scan_dirs: list[str]) -> list[Path]:
    paths: list[Path] = []
    for rel in scan_dirs:
        folder = PROJECT_ROOT / rel.replace("/", os.sep)
        if not folder.is_dir():
            continue
        for p in folder.rglob("*"):
            if p.suffix in (".h", ".hpp"):
                paths.append(p)
    return paths


def parse_with_regex(filepath: Path) -> list[tuple[str, str, list[tuple[str, str]]]]:
    text = filepath.read_text(encoding="utf-8", errors="replace")
    results: list[tuple[str, str, list[tuple[str, str]]]] = []
    text = re.sub(r"//[^\n]*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)

    namespace = ""
    for m in re.finditer(r"namespace\s+(\w+)\s*\{", text):
        namespace = m.group(1) + "::"

    struct_pattern = re.compile(r"\bstruct\s+(\w+)(?:\s*:\s*[^{]+)?\s*\{")
    method_pattern = re.compile(r"(?:[\w:]+\s+)+\s*(\w+)\s*\([^)]*\)\s*(?:const)?\s*[{;]")

    pos = 0
    while True:
        m = struct_pattern.search(text, pos)
        if not m:
            break
        name = m.group(1)
        start = m.end()
        depth = 1
        i = start
        while i < len(text) and depth > 0:
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
            i += 1
        body = text[start : i - 1]
        pos = i

        if "template" in text[max(0, m.start() - 50) : m.start()]:
            continue
        if name.startswith("_") or name == "TEMP":
            continue

        in_public = True
        methods: list[tuple[str, str]] = []
        for line in body.split("\n"):
            line = line.strip()
            if line == "private:" or line == "protected:":
                in_public = False
            elif line == "public:":
                in_public = True
            elif in_public:
                for mm in method_pattern.finditer(line):
                    fn = mm.group(1)
                    skip = ("if", "for", "while", "switch", "return", "constexpr", "static", "path", "name")
                    if fn in skip or fn == name:
                        continue
                    if not any(m[0] == fn for m in methods):
                        methods.append((fn, "?"))
        if methods:
            full_name = f"{namespace}{name}" if namespace else name
            results.append((full_name, name, methods))
    return results


def resolve_component_type(short_name: str, full_name: str) -> str:
    return full_name or short_name


def gen_unmarshal(arg_type: str, idx: int) -> str:
    if arg_type == "float" or arg_type == "f32":
        return f"(f32)duk_require_number(ctx, {idx})"
    if arg_type == "u32" or arg_type == "uint32_t":
        return f"(u32)duk_require_uint(ctx, {idx})"
    if arg_type == "string":
        return f"duk_require_string(ctx, {idx})"
    if arg_type == "int" or arg_type == "i32":
        return f"(int)duk_require_int(ctx, {idx})"
    if arg_type == "bool":
        return f"duk_to_boolean(ctx, {idx})"
    if arg_type == "vec3" or arg_type == "gm::vec3":
        return f"readVec3(ctx, {idx})"
    return f"duk_require_number(ctx, {idx})"




def gen_method_callback(
    cpp_type: str, short_name: str, method: str, params: list[str], ret: str
) -> str:
    cb_name = f"duk_{short_name}_{method}"
    lines = [
        f"static duk_ret_t {cb_name}(duk_context* ctx) {{",
        "	duk_push_this(ctx);",
        '	duk_get_prop_string(ctx, -1, "\\xFF" "ptr");',
        "	void* v = duk_to_pointer(ctx, -1);",
        "	duk_pop_2(ctx);",
        "	if (!v) return 0;",
        f"	auto* p = static_cast<{cpp_type}*>(v);",
    ]
    if ret == "void":
        if not params:
            lines.append(f"	p->{method}();")
        else:
            args = ", ".join(gen_unmarshal(t, i) for i, t in enumerate(params))
            lines.append(f"	p->{method}({args});")
        lines.append("	return dukRetNone(ctx);")
    else:
        if not params:
            lines.append(f"	auto result = p->{method}();")
        else:
            args = ", ".join(gen_unmarshal(t, i) for i, t in enumerate(params))
            lines.append(f"	auto result = p->{method}({args});")
        if ret == "vec3":
            lines.append("	duk_push_object(ctx);")
            lines.append('	duk_push_number(ctx, result[0]); duk_put_prop_string(ctx, -2, "0");')
            lines.append('	duk_push_number(ctx, result[1]); duk_put_prop_string(ctx, -2, "1");')
            lines.append('	duk_push_number(ctx, result[2]); duk_put_prop_string(ctx, -2, "2");')
            lines.append("	return 1;")
        else:
            lines.append(f"	return dukRetNumber(ctx, static_cast<double>(result));")
    lines.append("}")
    return "\n".join(lines)


def generate_inc(
    components: list[tuple[str, str, list[tuple[str, str]]]], output_path: Path
) -> None:
    lines = [
        "/* 自动生成，请勿手工编辑。运行 script/tools/bindgen.py 重新生成 */",
        "",
        "// 从栈 idx 处读取 JS 对象 {0:x,1:y,2:z} 或 {x,y,z}，转为 gm::vec3",
        "static gm::vec3 readVec3(duk_context* ctx, int idx) {",
        "	gm::vec3 v{0,0,0};",
        '	auto num = [&](const char* k) -> float {',
        "		duk_get_prop_string(ctx, idx, k);",
        "		float r = duk_is_number(ctx, -1) ? (f32)duk_to_number(ctx, -1) : 0;",
        "		duk_pop(ctx);",
        "		return r;",
        "	};",
        '	if (duk_has_prop_string(ctx, idx, "0")) { v[0]=num("0"); v[1]=num("1"); v[2]=num("2"); }',
        '	else { v[0]=num("x"); v[1]=num("y"); v[2]=num("z"); }',
        "	return v;",
        "}",
        "",
    ]

    # 为每个组件生成方法回调
    for full_name, short_name, methods in components:
        cpp_type = resolve_component_type(short_name, full_name)
        sigs = SIG_MAP.get(short_name, {})
        for fn_name, _ in methods:
            params, ret = sigs.get(fn_name, ([], "void"))
            if not params and fn_name not in sigs:
                params, ret = ["float"], "void"  # 默认占位
            lines.append(gen_method_callback(cpp_type, short_name, fn_name, params, ret))
            lines.append("")
    lines.append("")

    # push 函数和 getComponent 注册
    get_reg_entries = []
    for full_name, short_name, methods in components:
        cpp_type = resolve_component_type(short_name, full_name)
        push_name = f"push{short_name}"
        lines.append(
            f"static void {push_name}(duk_context* ctx, {cpp_type}* ptr) {{"
        )
        lines.append("	duk_push_object(ctx);")
        lines.append('	duk_push_pointer(ctx, ptr);')
        lines.append('	duk_put_prop_string(ctx, -2, "\\xFF" "ptr");')
        for fn_name, _ in methods:
            cb = f"duk_{short_name}_{fn_name}"
            nargs = len(SIG_MAP.get(short_name, {}).get(fn_name, ([], ""))[0])
            lines.append(f'	bindFunc(ctx, "{fn_name}", {cb}, {nargs});')
        lines.append("}")
        lines.append("")
        get_reg_entries.append((short_name, cpp_type, push_name))
    lines.append("")

    # g_getRegistry 和 registerAutoBindings
    lines.extend([
        "using GetComponentFn = std::function<void(duk_context*, gg::EntityID)>;",
        "static std::unordered_map<std::string, GetComponentFn> g_getRegistry;",
        "",
        "static void registerGetBindings() {",
        "	if (!g_getRegistry.empty()) return;",
    ])
    for short_name, cpp_type, push_name in get_reg_entries:
        lines.append(f'	g_getRegistry["{short_name}"] = [](duk_context* ctx, gg::EntityID ent) {{')
        lines.append("		auto* q = g_run.adm->querier;")
        lines.append(f"		auto* p = q->getComponent<{cpp_type}>(ent);")
        lines.append("		if (p) " + push_name + "(ctx, p);")
        lines.append("	};")
    lines.extend([
        "}",
        "",
        "static duk_ret_t duk_getComponent(duk_context* ctx) {",
        "	if (!g_run.adm || !g_run.adm->querier) return 0;",
        "	gg::EntityID ent = (gg::EntityID)duk_require_uint(ctx, 0);",
        '	const char* name = duk_require_string(ctx, 1);',
        "	auto it = g_getRegistry.find(name);",
        "	if (it == g_getRegistry.end()) { duk_push_undefined(ctx); return 1; }",
        "	it->second(ctx, ent);",
        "	return duk_get_top(ctx) > 0 ? 1 : 0;",
        "}",
        "",
        "static void registerAutoBindings(duk_context* duk) {",
        "	registerGetBindings();",
        '	bindFunc(duk, "getComponent", duk_getComponent, 2);',
        "}",
    ])

    content = "\n".join(lines)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(content, encoding="utf-8")
    print(f"已生成: {output_path}")

    # 列出生成的组件
    for full, short, methods in components:
        print(f"  - {short}: {[m[0] for m in methods]}")


def main() -> int:
    config = load_config()
    if len(sys.argv) >= 2:
        scan_dirs = [sys.argv[1]]
    else:
        scan_dirs = config["scan_dirs"]
    if not scan_dirs:
        print("用法: python bindgen.py <文件夹路径>")
        print("示例: python bindgen.py startup/src/BasicSystem/sceneSystem")
        return 1

    paths = collect_header_paths(scan_dirs)
    if not paths:
        print(f"未找到头文件: {scan_dirs}")
        return 1

    all_components: list[tuple[str, str, list[tuple[str, str]]]] = []
    seen: set[str] = set()

    for p in paths:
        for full, short, methods in parse_with_regex(p):
            if short in seen or short in SKIP_STRUCTS:
                continue
            seen.add(short)
            all_components.append((full, short, methods))

    if not all_components:
        print("未解析到任何组件")
        return 1

    generate_inc(all_components, OUTPUT_FILE)
    return 0


if __name__ == "__main__":
    sys.exit(main())
