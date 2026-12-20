import html
import json
import pathlib

HERE = pathlib.Path(__file__).parent
DATA = json.loads((HERE / "floors.json").read_text())
FLOORS = DATA["floors"]
LEGEND = DATA["legend"]


def esc(text):
    return html.escape(str(text))


def page(title, body):
    return (
        "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
        f"<title>{esc(title)}</title>\n<link rel=\"stylesheet\" href=\"style.css\">\n"
        f"</head>\n<body>\n<main>\n{body}\n</main>\n</body>\n</html>\n"
    )


MARKS = "@23456789abcd"


def mark_of(n):
    return MARKS[n - 1]


def cell(c):
    if c in MARKS and c != "@":
        return f'<i data-c="0">{c}</i>'
    return f'<i data-c="{esc(c)}" title="{esc(LEGEND.get(c, ["", ""])[1])}"></i>'


def stitch(floor):
    rows = len(floor["screens"][0]["map"])
    out = []
    for y in range(rows):
        line = "".join(s["map"][y] for s in floor["screens"])
        out.append(line.replace(">", "."))
    return out


def grid(rows):
    width = max(len(r) for r in rows)
    cells = "".join(cell(c) for r in rows for c in r.ljust(width))
    return f'<div class="grid" style="grid-template-columns:repeat({width},17px)">{cells}</div>'


def legend_block():
    items = "".join(
        f'<span>{grid([k])} {esc(v[0])}</span>' for k, v in LEGEND.items()
    )
    return f'<h2>Legend</h2>\n<div class="legend">{items}</div>'


def rows(pairs):
    body = "".join(
        f"<tr><th>{esc(k)}</th><td>{v}</td></tr>" for k, v in pairs if v
    )
    return f"<table>{body}</table>"


def task_table(tasks):
    head = (
        "<tr><th>#</th><th>Mark</th><th>Task</th><th>What the player does</th>"
        "<th>Presses</th><th>Why it is there</th><th>Keep?</th></tr>"
    )
    body = "".join(
        f'<tr><td class="tn">{t["n"]}</td><td class="tn">{esc(mark_of(t["n"]))}</td>'
        f'<td>{esc(t["name"])}</td>'
        f'<td>{esc(t["do"])}</td><td>{esc(t["keys"])}</td>'
        f'<td>{esc(t["purpose"])}</td><td class="keep">?</td></tr>'
        for t in tasks
    )
    return f'<table class="tasks">{head}{body}</table>'


def floor_page(floor, prev_floor, next_floor):
    keys = "".join(f"<kbd>{esc(s)}</kbd>" for s in floor["spells"])
    card = (
        '<div class="card">'
        f'<div class="num">Floor {floor["n"]:02d}</div>'
        f'<h1>{esc(floor["title"])}</h1>'
        f'<div class="sub">{esc(floor["card"])}</div>'
        f'<div class="spells">{keys}</div>'
        f'<div class="zone">{esc(floor["zone"])}</div>'
        "</div>"
    )
    enemy = floor.get("enemy")
    reuse = ", ".join(f"<kbd>{esc(s)}</kbd>" for s in floor["reuse"])
    facts = rows(
        [
            ("Teaches", esc(floor["teaches"])),
            ("Inscription", f'<kbd>{esc(floor["inscription"])}</kbd>'),
            ("The gate", esc(floor["gate"])),
            ("Enemy", esc(enemy) if enemy else "None."),
            ("Reuses", reuse or "Nothing. This is the first floor."),
            ("Exit", esc(floor["exit"])),
            ("Tasks", f'{len(floor["tasks"])} tasks across {len(floor["screens"])} screens. '
                       f'Target {floor["budget"]["task_target"]}, cap {floor["budget"]["task_cap"]}.'),
            ("Presses", f'About {floor["budget"]["presses"]}. '
                        f'The ceiling is {floor["budget"]["press_ceiling"]}, estimated 2026-12-19, not yet measured.'),
        ]
    )
    by_n = {t["n"]: t for t in floor["tasks"]}
    screens = "".join(
        f'<div class="screen"><h3>{esc(s["name"])}</h3>'
        f'<div class="beat">{esc(s["beat"])} &middot; tasks '
        f'{esc(", ".join(str(n) for n in s["tasks"]))}</div>'
        f'{grid(s["map"])}'
        f'<p class="note">{esc(s["note"])}</p>'
        f'{task_table([by_n[n] for n in s["tasks"]])}</div>'
        for s in floor["screens"]
    )
    open_items = "".join(f"<li>{esc(q)}</li>" for q in floor["open"])
    nav = (
        '<div class="nav">'
        + (f'<a href="{prev_floor["id"]}.html">&larr; {esc(prev_floor["title"])}</a>' if prev_floor else "<span></span>")
        + '<a href="index.html">All floors</a>'
        + (f'<a href="{next_floor["id"]}.html">{esc(next_floor["title"])} &rarr;</a>' if next_floor else "<span></span>")
        + "</div>"
    )
    body = (
        f"{card}\n<h2>What this floor does</h2>\n{facts}\n"
        f'<h2>Why it exists</h2>\n<p class="note">{esc(floor["why"])}</p>\n'
        f"<h2>The floor, screen by screen</h2>\n{screens}\n"
        f"{legend_block()}\n"
        f"<h2>Not decided yet</h2>\n<ul>{open_items}</ul>\n{nav}"
    )
    return page(f'{floor["title"]} — Unwritten', body)


def index_page():
    items = "".join(
        f'<li><a href="{r["id"]}.html">Floor {r["n"]:02d} — {esc(r["title"])}</a> '
        + "".join(f"<kbd>{esc(s)}</kbd>" for s in r["spells"])
        + "</li>"
        for r in FLOORS
    )
    body = (
        '<div class="card"><div class="num">Unwritten</div>'
        "<h1>The Floors</h1>"
        '<div class="sub">Every floor, and the spell it teaches.</div></div>'
        f'<h2>Built so far</h2>\n<ul class="index">{items}</ul>'
        '<p class="note">The plan for every floor is in '
        '<code>docs/floors.md</code>. A floor gets a page here once it is designed.</p>'
    )
    return page("The Floors — Unwritten", body)


def export_maps():
    out = HERE.parent.parent / "assets" / "floors"
    out.mkdir(parents=True, exist_ok=True)
    for floor in FLOORS:
        path = out / f'{floor["id"]}.txt'
        path.write_text("\n".join(stitch(floor)) + "\n")
        print(f"wrote {path.relative_to(HERE.parent.parent)}")


def main():
    export_maps()
    (HERE / "index.html").write_text(index_page())
    for i, floor in enumerate(FLOORS):
        prev_floor = FLOORS[i - 1] if i else None
        next_floor = FLOORS[i + 1] if i + 1 < len(FLOORS) else None
        (HERE / f'{floor["id"]}.html').write_text(floor_page(floor, prev_floor, next_floor))
    print(f"wrote index.html and {len(FLOORS)} floor page(s)")


main()
