#!/usr/bin/env python3

"""Generate VKECPP API wrapper for PXC.

This script orchestrates the API generation process:
1. Uses CastXML to extract C++ API information to XML
2. Generates PXC wrapper code from the XML
"""

from __future__ import annotations

import re
import sys
import platform
from pathlib import Path

sys.path.append(str(Path(__file__).resolve().parent /
  '/usr/local/share/pxclib/script'))
from castxml_generate_xml import CastXMLGenerate
from generate_px_wrapper import GeneratePxWrapper

def main() -> int:
    """Main entry point for vkecpp API generation."""
    try:
        # Change to script directory
        script_dir = Path(__file__).resolve().parent
        import os
        os.chdir(script_dir)
        
        vulkan_sdk = os.environ.get("VULKAN_SDK", "../../../vulkan/1.4.313.0/x86_64")
        
        print("Step 1: Generating XML from vkecpp headers using CastXML...")
        castxml_command: list[str]
        os_name = platform.system()
        if os_name == "Linux":
            castxml_command = [
                "castxml",
                "--castxml-gccxml",
                "--castxml-cc-gnu",
                "g++-11",
                "-std=c++20",
                "-I../../glm",
                "-I../thirdparty/tinyobjloader",
                "-I../thirdparty/imgui",
                "-I../thirdparty/stb",
                f"-I{vulkan_sdk}/include",
                f"-I{vulkan_sdk}/include/SPIRV-Reflect",
                "-I../../SDL3/include",
            ]
        elif os_name == "Darwin":
            castxml_command = [
                "castxml",
                "--castxml-gccxml",
                "--castxml-cc-gnu",
                "g++",
                "-std=c++20",
                "-I../../glm",
                "-I../thirdparty/tinyobjloader",
                "-I../thirdparty/imgui",
                "-I../thirdparty/stb",
                f"-I{vulkan_sdk}/include",
                "-I../../SPIRV-Reflect",
                "-I../../SDL3/include",
            ]
        else:
            raise RuntimeError(f"Unsupported OS: {os_name}")
        xml_generator = CastXMLGenerate(
            include_path=Path(f"..").resolve(),
            filter_regex=re.compile(r"(vke_|vketest)"),
            exclude_regex=None,
            castxml_command=castxml_command,
        )
        xml_generator.generate()
        print("  ✓ XML generation complete")
        
        print("\nStep 2: Generating PXC wrapper from XML...")
        vkecpp_path=str(Path(f"../vkecpp").resolve())
        filter_path_regex: re.Pattern[str]
        if os_name == "Linux":
            filter_path_regex = re.compile(
                r"(vkecpp|vulkan)"
            )
        elif os_name == "Darwin":
            filter_path_regex = re.compile(
                r"(vkecpp|VulkanSDK)"
            )
        GeneratePxWrapper(
            xml_filename = "castxml.xml",
            px_filename = "vke.px",
            filter_path_regex = filter_path_regex,
            filter_export_regex = re.compile(
                r"(^vke|^Vk|^Vma)"
            ),
            filter_extern_regex = re.compile(
                r"(^SDL_)"
            ),
            types_mt = {
            },
            px_header = (
                "public namespace vkepx::vke \"export-unsafe\";\n"
                "public import core::common -;\n"
                "public import core::container::raw -;\n"
                "public import core::pointer::raw -;\n"
                "public import core::meta m;\n"
                "public import core::meta::vararg va;\n"
                "public import vkepx::base -;\n"
            ),
            px_namespace="vkepx::vke",
            filter_entity_callback = lambda ent: True,
        ).run()
        GeneratePxWrapper(
            xml_filename = "castxml.xml",
            px_filename = "sdl.px",
            filter_path_regex = filter_path_regex,
            filter_export_regex = re.compile(
                r"(^SDL_)"
            ),
            filter_extern_regex = re.compile(
                r"(^vke|^Vk|^Vma)"
            ),
            types_mt = {
            },
            px_header = (
                "public namespace vkepx::sdl \"export-unsafe\";\n"
                "public import core::common -;\n"
                "public import core::container::raw -;\n"
                "public import core::pointer::raw -;\n"
                "public import core::meta m;\n"
                "public import core::meta::vararg va;\n"
                "public import vkepx::base -;\n"
            ),
            px_namespace="vkepx::sdl",
            filter_entity_callback = lambda ent: True,
        ).run()
        print("  ✓ PXC wrapper generation complete")
        
        print("\n✓ API generation completed successfully!")
        return 0
        
    except Exception as e:
        print(f"\n✗ Error during API generation: {e}", file=sys.stderr)
        import traceback
        traceback.print_exc()
        return 1

if __name__ == "__main__":
    sys.exit(main())

