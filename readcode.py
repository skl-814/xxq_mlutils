import pathlib
import os,sys

wd = pathlib.Path("./")
script_path = pathlib.Path(__file__).resolve()
ignore_names = {"include", "lib", "tinyfiledialogs", ".git", ".github"}


def get_fnl(path: pathlib.Path) -> list[pathlib.Path]:
    l = []
    for x in os.listdir(path):
        if x in ignore_names:
            continue

        px = path / x
        if px.resolve() == script_path:
            continue

        try:
            os.listdir(px)
        except Exception:
            l.append(px)
            continue

        l += get_fnl(px)

    return l

file_l = get_fnl(wd)

dir_tree = ""

with os.popen(f"tree {wd}") as p:
    dir_tree += f"```text\n{p.read()}\n```\n"

file_txts = ""
for fpath in file_l:
    with os.popen(f"file {fpath}") as p:
        txt = p.read()
    
    if "ASCII" in txt:
        # gen file content
        with open(fpath, 'rt', encoding='utf-8', errors='ignore') as f:
            print(F"reading {fpath}")
            file_txts += f"\n{fpath}:\n```txt\n{f.read()}\n```\n"


with open("read_code_save.txt", "wt", encoding="utf-8", errors="replace") as f:
    f.write(dir_tree)
    f.write("\n\n")
    f.write(file_txts)