#!/usr/bin/env python3
"""Check local Markdown links and Keil source references."""

from pathlib import Path
import re
import xml.etree.ElementTree as ET


ROOT = Path(__file__).resolve().parent.parent
LINK_PATTERN = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")


def check_markdown_links() -> list[str]:
    problems = []
    for markdown in ROOT.rglob("*.md"):
        text = markdown.read_text(encoding="utf-8")
        for target in LINK_PATTERN.findall(text):
            target = target.strip().strip("<>")
            if target.startswith(("http://", "https://", "#")):
                continue
            target = target.split("#", 1)[0]
            if target and not (markdown.parent / target).resolve().exists():
                problems.append(f"{markdown.relative_to(ROOT)} -> {target}")
    return problems


def check_keil_paths() -> list[str]:
    project = ROOT / "firmware" / "BalanceCar.uvprojx"
    if not project.exists():
        return [f"missing project: {project.relative_to(ROOT)}"]

    problems = []
    tree = ET.parse(project)
    for node in tree.findall(".//FilePath"):
        value = (node.text or "").strip()
        if not value.startswith(".\\"):
            continue
        path = project.parent / value[2:].replace("\\", "/")
        if not path.exists():
            problems.append(f"uvprojx -> {value}")
    return problems


def main() -> None:
    problems = check_markdown_links() + check_keil_paths()
    if problems:
        print(f"Found {len(problems)} problem(s):")
        for problem in problems:
            print(f"  {problem}")
        raise SystemExit(1)
    print("Repository checks passed.")


if __name__ == "__main__":
    main()
