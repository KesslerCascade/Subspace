"use strict";

(() => {
const PAGES = [["", "Overview"], ["ships", "Ships"], ["runs", "Runs"], ["items", "Items"], ["systems", "Systems"], ["sectors", "Sectors"]];
const FILTERS = ["ship", "result", "last", "from", "to", "streak", "item", "sector", "q"];
const RESULTS = { won: "Won", lost: "Lost", abandoned: "Given up" };
const DIFFICULTY = ["Easy", "Normal", "Hard"];
const WHY = { Destroyed: "ship destroyed", CrewDead: "crew died" };
const TITLE = document.title;    // Subspace has put the chosen one there
const $ = id => document.getElementById(id);

if (!window.FTLSTATS) {
    $("main").textContent = "No data yet.";
    return;
}
const data = Stats.prepare(window.FTLSTATS);

/* ---------- Parts ---------- */

// Texts only ever become text, as the names and notes of runs can have anything in them
function el(tag, attrs, ...children) {
    const svg = ["svg", "g", "path", "rect", "line", "circle", "text"].includes(tag) || (attrs && attrs.svg);
    const e = svg ? document.createElementNS("http://www.w3.org/2000/svg", tag) : document.createElement(tag);
    for (const [k, v] of Object.entries(attrs || {})) {
        if (k === "svg" || v === undefined || v === null || v === false)
            continue;
        if (k.startsWith("on"))
            e.addEventListener(k.slice(2), v);
        else
            e.setAttribute(k, v === true ? "" : v);
    }
    e.append(...children.flat(9).filter(c => c !== null && c !== undefined && c !== false));
    return e;
}

const num = (v, digits = 0) => v === null || v === undefined ? "–" :
    v.toLocaleString("en-US", { minimumFractionDigits: digits, maximumFractionDigits: digits });
const pct = (v, digits = 0) => v === null ? "–" : num(v * 100, digits) + "%";
const count = (n, one, many) => `${num(n)} ${n === 1 ? one : many || one + "s"}`;
const nameOf = (type, id) => (data.names[`${type}/${id}`] || { t: id }).t;

function pic(type, id, kind, title) {
    const known = (data.names[`${type}/${id}`] || {}).p;
    return known ? el("span", { class: "pic " + kind, title },
                      el("img", { src: `img/${type.toLowerCase()}-${id}.png`, alt: title || "", loading: "lazy" })) :
        title ? el("span", { class: "faint" }, title) : null;
}

const shipLink = (id, label) => el("a", { class: "withpic", href: link("ships", { ship: id }) }, pic("Ship", id, "ship"), label || data.labels[id] || id);
const result = r => el("span", { class: "result " + (r.won ? "won" : "lost") }, (r.won ? "✓ " : "✕ ") + (RESULTS[r.end] || r.end));

function weapons(r) {
    if (!r.weapons)
        return el("span", { class: "faint" }, "–");
    return el("span", { class: "arms" }, r.weapons.map(id => pic("Weapon", id, "item", nameOf("Weapon", id))));
}

function rate(v) {
    return v === null ? "–" : el("span", { class: "rate" }, el("span", {}, el("i", { style: `width:${v * 100}%` })), pct(v));
}

function section(title, sub, ...children) {
    return el("section", {}, el("div", { class: "head" }, el("div", {}, el("h2", {}, title), sub && el("p", { class: "sub" }, sub))), children);
}

const tile = (label, value, small) => el("div", { class: "tile" }, el("span", {}, label), el("b", {}, value), small && el("small", {}, small));

/* ---------- Tooltip ---------- */

const tip = $("tip");
function showTip(x, y, lines) {
    tip.replaceChildren(el("b", {}, lines[0]), ...lines.slice(1).filter(Boolean).map(t => el("span", {}, t)));
    tip.hidden = false;
    const w = tip.offsetWidth, h = tip.offsetHeight;
    tip.style.left = Math.max(6, Math.min(x + 14, innerWidth - w - 6)) + "px";
    tip.style.top = (y - h - 12 < 6 ? y + 18 : y - h - 12) + "px";
}
const hideTip = () => { tip.hidden = true; };
function tipped(lines) {
    return {
        onpointermove: e => showTip(e.clientX, e.clientY, lines), onpointerleave: hideTip, onblur: hideTip,
        onfocus: e => { const r = e.currentTarget.getBoundingClientRect(); showTip(r.left + r.width / 2, r.top, lines); }
    };
}

/* ---------- Tables ---------- */

// A column has a title, what to sort by, and what to show; text is for the ones that aren't numbers
function table(cols, rows, { sort, key = "sort", limit } = {}) {
    const wrap = el("div", { class: "scroll" });
    let shown = limit || Infinity;
    const wanted = state.params[key] || sort || "";
    let by = wanted.replace("-", ""), down = wanted.startsWith("-");
    const draw = focus => {
        const col = cols.find(c => c.id === by);
        let list = rows;
        if (col) {
            const val = r => { const v = col.by(r); return v === undefined ? null : v; };
            list = [...rows].sort((a, b) => {
                const x = val(a), y = val(b);
                if (x === null || y === null)
                    return (x === null) - (y === null);
                return (typeof x === "string" ? x.localeCompare(y) : x - y) * (down ? -1 : 1);
            });
        }
        const head = el("tr", {}, cols.map(c => el("th", {
            class: [c.text ? "" : "num", c.wide ? "wide" : ""].join(" "), scope: "col",
            "aria-sort": c.id && c.id === by ? (down ? "descending" : "ascending") : undefined, title: c.tip
        }, c.by ? el("button", { type: "button", "data-col": c.id, onclick: () => {
            down = by === c.id ? !down : !c.text;
            by = c.id;
            setParams({ [key]: (down ? "-" : "") + by }, true);
            draw(c.id);
        } }, c.title + (c.id === by ? (down ? " ↓" : " ↑") : "")) : c.title)));
        const body = el("tbody", {});
        for (const r of list.slice(0, shown)) {
            const tr = el("tr", {}, cols.map(c =>
                el("td", { class: [c.cls || (c.text ? "" : "num"), c.wide ? "wide" : ""].join(" ") }, c.show(r, () => tr))));
            body.append(tr);
        }
        wrap.replaceChildren(el("table", {}, el("thead", {}, head), body));
        if (list.length > shown)
            wrap.append(el("p", { class: "more" }, el("button", { type: "button", onclick: () => { shown = Infinity; draw(); } }, `Show all ${num(list.length)}`)));
        if (focus)
            wrap.querySelector(`[data-col="${focus}"]`).focus();
    };
    draw();
    return wrap;
}

// The numbers of a chart. Made when it is opened.
function asTable(head, rows) {
    const d = el("details", { class: "more", ontoggle: () => {
        if (d.open && d.children.length === 1)
            d.append(el("div", { class: "scroll" }, el("table", {},
                el("thead", {}, el("tr", {}, head.map((t, i) => el("th", { class: i ? "num" : "", scope: "col" }, t)))),
                el("tbody", {}, rows().map(r => el("tr", {}, r.map((t, i) => el("td", { class: i ? "num" : "" }, t))))))));
    } }, el("summary", {}, "Table"));
    return d;
}

/* ---------- Charts ---------- */

const drawn = [];   // those on the page, to draw them again when its width changes
function chart(draw, height, label) {
    const box = el("div", { class: "chart" });
    const go = () => {
        const w = box.clientWidth;
        if (w > 0) {
            const svg = el("svg", { viewBox: `0 0 ${w} ${height}`, height, role: "group", "aria-label": label });
            draw(svg, w, height);
            box.replaceChildren(svg);
        }
    };
    drawn.push(go);
    return box;
}

function ticks(max) {
    const raw = max / 4, mag = 10 ** Math.floor(Math.log10(raw || 1));
    const step = Math.max(1, [1, 2, 2.5, 5, 10].map(m => m * mag).find(s => s >= raw && Number.isInteger(s)) || 1);
    const list = [];
    for (let v = 0; v < max + step; v += step)
        list.push(v);
    return list;
}

function yAxis(svg, list, y, left, right, show = num) {
    for (const v of list) {
        svg.append(el("line", { class: v ? "grid" : "axis", x1: left, x2: right, y1: y(v), y2: y(v) }),
                   el("text", { x: left - 7, y: y(v) + 4, "text-anchor": "end" }, show(v)));
    }
}

const column = (x, top, w, bottom) => {
    const r = Math.min(4, w / 2, bottom - top);
    return `M${x},${bottom}V${top + r}Q${x},${top} ${x + r},${top}H${x + w - r}Q${x + w},${top} ${x + w},${top + r}V${bottom}Z`;
};

// bars: value, tip (lines), and if wanted, href, label (on top), name (below), soft
function columns(bars, height, label) {
    return chart((svg, w, h) => {
        const left = 42, right = w - 2, top = 20, bottom = h - (bars.some(b => b.name) ? 24 : 6);
        const list = ticks(Math.max(...bars.map(b => b.value), 1)), max = list[list.length - 1];
        const y = v => bottom - (bottom - top) * v / max, band = (right - left) / bars.length;
        const bw = Math.min(24, Math.max(1, band - 2));
        yAxis(svg, list, y, left, right);
        bars.forEach((b, i) => {
            const x = left + band * i + (band - bw) / 2;
            const g = el(b.href ? "a" : "g", { svg: true, href: b.href, tabindex: 0, role: b.href ? undefined : "img", "aria-label": b.tip.filter(Boolean).join(", "), ...tipped(b.tip) },
                b.value > 0 && el("path", { class: "mark" + (b.soft ? " soft" : ""), d: column(x, y(b.value), bw, bottom) }),
                el("rect", { class: "hit", x: left + band * i, y: top, width: band, height: bottom - top }));
            svg.append(g);
            if (b.label)
                svg.append(el("text", { class: "strong", x: Math.min(Math.max(x + bw / 2, left + 10), right - 12), y: y(b.value) - 6, "text-anchor": "middle" }, b.label));
            if (b.name)
                svg.append(el("text", { x: x + bw / 2, y: bottom + 17, "text-anchor": "middle" }, b.name));
        });
    }, height, label);
}

// The winrate at each of the points
function line(points, height, label, tipOf) {
    return chart((svg, w, h) => {
        const left = 42, right = w - 46, top = 10, bottom = h - 24;
        const low = Math.max(0, Math.floor(Math.min(...points.map(p => p.rate)) * 10 - 1) / 10);
        const y = v => bottom - (bottom - top) * (v - low) / (1 - low), x = i => left + (right - left) * i / Math.max(1, points.length - 1);
        for (let v = Math.ceil(low * 5) / 5; v <= 1.001; v += .2)
            svg.append(el("line", { class: "grid", x1: left, x2: right, y1: y(v), y2: y(v) }), el("text", { x: left - 7, y: y(v) + 4, "text-anchor": "end" }, pct(v)));
        svg.append(el("line", { class: "axis", x1: left, x2: right, y1: bottom, y2: bottom }));
        svg.append(el("text", { x: left, y: bottom + 17 }, points[0].run.day.slice(0, 7)),
                   el("text", { x: right, y: bottom + 17, "text-anchor": "end" }, points[points.length - 1].run.day.slice(0, 7)));
        svg.append(el("path", { class: "line", d: points.map((p, i) => `${i ? "L" : "M"}${x(i).toFixed(1)},${y(p.rate).toFixed(1)}`).join("") }));
        const last = points.length - 1;
        svg.append(el("circle", { class: "dot", cx: x(last), cy: y(points[last].rate), r: 4.5 }),
                   el("text", { class: "strong", x: right + 9, y: y(points[last].rate) + 4 }, pct(points[last].rate)));
        const cross = el("line", { class: "cross", y1: top, y2: bottom, visibility: "hidden" }), dot = el("circle", { class: "dot", r: 4.5, visibility: "hidden" });
        let at = last;
        const show = i => {
            at = Math.max(0, Math.min(last, i));
            const p = points[at];
            for (const [k, v] of [["x1", x(at)], ["x2", x(at)], ["visibility", "visible"]])
                cross.setAttribute(k, v);
            for (const [k, v] of [["cx", x(at)], ["cy", y(p.rate)], ["visibility", "visible"]])
                dot.setAttribute(k, v);
            const box = svg.getBoundingClientRect();
            showTip(box.left + x(at), box.top + y(p.rate), tipOf(p));
        };
        const hide = () => { hideTip(); cross.setAttribute("visibility", "hidden"); dot.setAttribute("visibility", "hidden"); };
        svg.append(cross, dot, el("rect", {
            class: "hit", x: left, y: top, width: right - left, height: bottom - top, tabindex: 0, role: "img",
            "aria-label": `${label}. Now ${pct(points[last].rate)}. The arrow keys go through it.`,
            onpointermove: e => show(Math.round((e.clientX - svg.getBoundingClientRect().left - left) / (right - left) * last)),
            onpointerleave: hide, onblur: hide, onfocus: () => show(at),
            onkeydown: e => {
                const step = { ArrowLeft: -1, ArrowRight: 1, PageUp: -20, PageDown: 20, Home: -last, End: last }[e.key];
                if (step) {
                    e.preventDefault();
                    show(at + step);
                }
            }
        }));
    }, height, label);
}

/* ---------- Pages ---------- */

function runColumns(many) {
    return [
        { id: "day", title: "Date", text: true, cls: "day", by: r => r.i, show: r => r.day },
        many && { id: "ship", title: "Ship", text: true, by: r => r.label, show: r => shipLink(r.ship, r.label) },
        { id: "name", title: "Name", text: true, by: r => r.name.toLowerCase(), show: r => el("a", { href: runLink(r) }, r.name || "(no name)") },
        { id: "won", title: "Result", text: true, by: r => r.end, show: result },
        { id: "score", title: "Score", by: r => r.score, show: r => num(r.score), wide: true },
        { id: "scrap", title: "Scrap", by: r => r.scrap, show: r => num(r.scrap) },
        { id: "free", title: "Items", tip: "Value of items found", by: r => r.free, show: r => num(r.free), wide: true },
        { id: "beacons", title: "Beacons", by: r => r.beacons, show: r => num(r.beacons), wide: true },
        { id: "ships", title: "Ships", tip: "Ships defeated", by: r => r.ships, show: r => num(r.ships), wide: true },
        { id: "dmg", title: "Damage", tip: "Damage to the hull", by: r => r.dmg, show: r => num(r.dmg), wide: true },
        { title: "Weapons", tip: "At the end of the run", text: true, show: weapons },
        { title: "", text: true, show: (r, row) => notesButton(r, row) }
    ].filter(Boolean);
}

function notesButton(r, row) {
    if (!r.notes)
        return null;
    const b = el("button", { type: "button", class: "plain", "aria-expanded": "false", onclick: () => {
        const open = b.getAttribute("aria-expanded") === "true";
        b.setAttribute("aria-expanded", String(!open));
        if (open)
            row().nextSibling.remove();
        else
            row().after(el("tr", {}, el("td", { class: "notes", colspan: row().children.length }, r.notes)));
    } }, "Notes");
    return b;
}

const runTable = (runs, options) => table(runColumns(!state.params.ship), runs, { sort: "-day", limit: 100, ...options });

function overview(runs) {
    const all = data.runs, s = data.streak, now = data.streaks.filter(x => x.end === "now").pop();
    const done = new Set(s.won), last = Stats.record(all.slice(-100)), total = Stats.record(all);
    const best = Math.max(...data.streaks.map(x => x.wins));
    const out = [el("section", {}, el("div", { class: "lead" },
        el("div", { class: "hero" }, el("b", {}, num(s.current)), el("span", {}, "Current streak")),
        el("div", { class: "tiles" },
            tile("Longest streak", num(s.longest)),
            tile("Winrate", pct(total.rate, 1), `${num(total.wins)} / ${num(total.runs)}`),
            all.length > 100 && tile("Last 100", pct(last.rate), `${last.wins} / ${last.runs}`),
            tile("Cycle", `${done.size} / ${data.ships.length}`))))];

    out.push(section("Current cycle", null, el("div", { class: "grid28" },
        data.ships.map(([id, label]) => el("a", { class: "cell" + (done.has(id) ? " won" : ""), href: link("ships", { ship: id }, true),
            "aria-label": `${label}, ${done.has(id) ? "won" : "not won yet"}` }, pic("Ship", id, "ship"), el("span", { class: "label" }, label))))));

    const list = data.streaks.filter(x => x.wins > 0);
    if (list.length > 1) {
        const ends = { lost: "Loss", reset: "Reset", now: "Current" };
        const text = x => [count(x.wins, "win"), `${all[x.from].day} to ${all[x.to].day}`, ends[x.end]];
        let named = false;
        out.push(section("Streaks", null,
            columns(list.map(x => {
                const label = x === now || (x.wins === best && !named) ? num(x.wins) : null;
                named = named || x.wins === best;
                return { value: x.wins, label, tip: text(x), href: link("runs", { streak: x.n + 1 }, true) };
            }), 210, "Wins in each streak"),
            asTable(["From", "To", "Wins", "End"], () => [...list].reverse().map(x => [all[x.from].day, all[x.to].day, num(x.wins), ends[x.end]]))));
    }

    const window = Math.min(100, Math.floor(runs.length / 4));
    if (window >= 10) {
        const points = Stats.trend(runs, window);
        const label = `Winrate, last ${window} runs`;
        out.push(section(label, null,
            line(points, 220, label, p => [pct(p.rate), `up to ${p.run.day}`, `${p.run.label}, ${p.run.name}`]),
            asTable(["Up to", "Run", "Winrate"], () => [...points].reverse().map(p => [p.run.day, p.run.name, pct(p.rate)]))));
    }
    out.push(section("Latest runs", null, table(runColumns(true), runs.slice(-10), { sort: "-day" }),
        runs.length > 10 && el("p", { class: "more" }, el("a", { href: link("runs") }, "All runs"))));
    return out;
}

function ships(runs) {
    if (state.params.ship)
        return oneShip(state.params.ship, runs);
    const rows = Stats.byShip(data, runs).filter(s => s.runs > 0);
    const avg = (id, title, tipText) => ({ id, title, tip: tipText, by: s => s[id].avg, show: s => num(s[id].avg), wide: id !== "scrap" });
    return [section("Ships", "Averages are for wins.", table([
        { id: "ship", title: "Ship", text: true, by: s => data.ships.findIndex(x => x[0] === s.id), show: s => shipLink(s.id, s.label) },
        { id: "runs", title: "Runs", by: s => s.runs, show: s => num(s.runs) },
        { id: "wins", title: "Won", by: s => s.wins, show: s => num(s.wins), wide: true },
        { id: "rate", title: "Winrate", by: s => s.rate, show: s => rate(s.rate) },
        avg("scrap", "Scrap"),
        { id: "least", title: "Min", tip: "Least scrap in a win", by: s => s.scrap.min, show: s => num(s.scrap.min), wide: true },
        { id: "most", title: "Max", tip: "Most scrap in any run", by: s => s.most, show: s => num(s.most), wide: true },
        avg("free", "Items", "Value of items found"), avg("beacons", "Beacons"),
        avg("ships", "Ships", "Ships defeated"), avg("score", "Score"), avg("dmg", "Damage", "Damage to the hull")
    ], rows, { sort: "ship" }), known(runs))];
}

// Some things are not known of all runs
function known(runs) {
    const won = runs.filter(r => r.won), free = won.filter(r => r.free !== null).length, dmg = won.filter(r => r.dmg !== null).length;
    return el("p", { class: "sub more" }, `Item value from ${count(free, "win")}, damage from ${num(dmg)}.`);
}

// Whole numbers and large ones don't need a fraction
const brief = v => num(v, v === null || Number.isInteger(v) || Math.abs(v) >= 100 ? 0 : 1);

// From rare to common
function shade(t) {
    const [a, b, part] = t < .5 ? [[30, 46, 71], [30, 98, 178], t * 2] : [[30, 98, 178], [140, 200, 255], t * 2 - 1];
    return `rgb(${a.map((v, i) => Math.round(v + (b[i] - v) * part)).join()})`;
}

// A line over all values that widens over the middle half of them, lighter where they are more common, with a tick at the median.
// The ends of the wide part are at half their height where that half ends.
let gradients = 0;
function range(s, min, max) {
    if (!s.n)
        return "–";
    const tips = [`Median ${brief(s.median)}, avg ${brief(s.avg)}`, `Middle 50%: ${brief(s.low)} to ${brief(s.high)}`, `Min ${brief(s.min)}, max ${brief(s.max)}`, `n = ${num(s.n)}`];
    const H = 26, MID = H / 2, TALL = 8, THIN = 2.5, SIDE = 4, CURVE = 7, STOPS = 40;
    const box = el("div", { class: "range", tabindex: 0, role: "img", "aria-label": tips.join(", "), ...tipped(tips) });
    const go = () => {
        const w = box.clientWidth;
        if (w <= 2 * SIDE)
            return;
        const x = v => SIDE + (max > min ? (v - min) / (max - min) * (w - 2 * SIDE) : 0), p = (px, dy) => `${px.toFixed(1)},${MID + dy}`;
        const a = x(s.min), b = x(s.max), l = x(s.low), r = x(s.high), m = x(s.median), id = `shade${++gradients}`, fill = `url(#${id})`;
        const inside = Math.min(CURVE, (r - l) / 2), before = Math.min(CURVE, l - a), after = Math.min(CURVE, b - r);
        const side = up => up ?
            `${p(l - before, -THIN)}C${p(l, -THIN)} ${p(l, -TALL)} ${p(l + inside, -TALL)}L${p(r - inside, -TALL)}C${p(r, -TALL)} ${p(r, -THIN)} ${p(r + after, -THIN)}` :
            `${p(r + after, THIN)}C${p(r, THIN)} ${p(r, TALL)} ${p(r - inside, TALL)}L${p(l + inside, TALL)}C${p(l, TALL)} ${p(l, THIN)} ${p(l - before, THIN)}`;
        box.replaceChildren(el("svg", { viewBox: `0 0 ${w} ${H}`, height: H },
            el("line", { class: "grid", x1: 0, x2: w, y1: MID, y2: MID }),
            min < 0 && el("line", { class: "axis", x1: x(0), x2: x(0), y1: 3, y2: H - 3 }),
            b > a && [
                el("linearGradient", { svg: true, id, gradientUnits: "userSpaceOnUse", x1: a, x2: b, y1: 0, y2: 0 },
                    Stats.density(s, STOPS, max - min).map((t, i) => el("stop", { svg: true, offset: (i + .5) / STOPS, "stop-color": shade(t ** 2) }))),
                el("rect", { x: a, width: b - a, y: MID - THIN, height: 2 * THIN, rx: THIN, fill }),
                el("path", { d: `M${side(true)}L${side(false)}Z`, fill })],
            el("line", { class: "gap", x1: m, x2: m, y1: 2, y2: H - 2 }), el("line", { class: "median", x1: m, x2: m, y1: 2, y2: H - 2 })));
    };
    drawn.push(go);
    queueMicrotask(go);     // it's in the page by then, also when a table is sorted
    return box;
}

function oneShip(id, runs) {
    const s = Stats.ship(runs), all = Stats.byShip(data, Stats.filter(data, { ...state.params, ship: "" }));
    const label = data.labels[id] || id;
    const out = [el("section", {}, el("div", { class: "head" }, pic("Ship", id, "big"), el("div", {}, el("h1", {}, label),
        el("p", { class: "sub" }, el("a", { href: link("ships", { ship: "" }) }, "All ships")))), el("div", { class: "tiles" },
        tile("Winrate", pct(s.rate, 1), `${num(s.wins)} / ${num(s.runs)}`), tile("Scrap", num(s.scrap.avg), "avg per win"),
        tile("Score", num(s.score.avg), "avg per win"), tile("Damage", num(s.dmg.avg), s.dmg.n ? "avg per win" : "not recorded")))];
    if (!runs.length)
        return [...out, el("p", { class: "empty" }, "No matching runs.")];
    if (s.wins) {
        const rows = [["scrap", "Scrap"], ["free", "Free items"], ["beacons", "Beacons"], ["ships", "Ships defeated"], ["score", "Score"], ["dmg", "Damage"]]
            .filter(([key]) => s[key].n).map(([key, title]) => ({ key, title, s: s[key], max: Math.max(...all.map(x => x[key].max || 0)) }));
        out.push(section("Wins", null, table([
            { title: "", text: true, show: r => r.title }, { title: "", text: true, show: r => range(r.s, 0, r.max) },
            { title: "Min", show: r => num(r.s.min), wide: true }, { title: "Median", show: r => num(r.s.median) }, { title: "Avg", show: r => num(r.s.avg) },
            { title: "Max", show: r => num(r.s.max), wide: true },
            { title: "Runs", show: r => num(r.s.n), wide: true }], rows, { key: "sort2" })));
    }
    out.push(section("Scrap per run", "Darker: lost.",
        columns(runs.map(r => ({ value: r.scrap, soft: !r.won, href: runLink(r), tip: [`${num(r.scrap)} scrap`, r.name, `${r.day}, ${RESULTS[r.end].toLowerCase()}`] })), 190, "Scrap per run")));
    out.push(section("Runs", null, runTable(runs)));
    return out;
}

function runsPage(runs) {
    return [section("Runs", null, runs.length ? runTable(runs) : el("p", { class: "empty" }, "No matching runs."))];
}

function oneRun(i) {
    const r = data.runs[i];
    if (!r)
        return [el("p", { class: "empty" }, "No such run.")];
    const before = data.runs[i - 1], after = data.runs[i + 1];
    const out = [el("section", {}, el("div", { class: "head" }, pic("Ship", r.ship, "big"), el("div", {}, el("h1", {}, r.name || "(no name)"),
        el("p", {}, el("a", { href: link("ships", { ship: r.ship }, true) }, r.label), " · ", r.day, " · ", result(r), r.why && ` (${WHY[r.why] || r.why})`),
        el("p", { class: "sub" }, [DIFFICULTY[r.diff], r.ver && `FTL ${r.ver}`, r.min && `~${num(r.min)} min`].filter(Boolean).join(" · "))),
        el("div", { class: "right switch" }, before && el("a", { href: runLink(before) }, "← Previous"), after && el("a", { href: runLink(after) }, "Next →"))),
        el("div", { class: "tiles" }, tile("Score", num(r.score)), tile("Scrap", num(r.scrap)), tile("Free items", num(r.free)), tile("Beacons", num(r.beacons)),
            tile("Ships defeated", num(r.ships)), tile("Damage", num(r.dmg))))];
    if (r.notes)
        out.push(section("Notes", null, el("p", { class: "notetext" }, r.notes)));

    const end = (r.things || []).filter(t => Stats.ATEND.includes(t[4]));
    if (r.things) {
        const group = (title, list) => list.length > 0 && el("div", {}, el("p", { class: "sub" }, title), el("div", { class: "arms" }, list));
        const of = (type, fate) => end.filter(t => t[0] === type && (!fate || t[4] === fate)).map(t => pic(type, t[1], "item", nameOf(type, t[1])));
        const crew = (r.things || []).filter(t => t[0] === "Crew" && !["died", "left"].includes(t[4]));
        out.push(section("Final loadout", null, el("div", { class: "tiles" },
            group("Weapons", of("Weapon", "used")), group("Drones", of("Drone", "used")),
            group("Augments", end.filter(t => t[0] === "Augment" && t[4] === "used").map(t => el("span", {}, nameOf("Augment", t[1]) + " "))),
            group("Cargo", ["Weapon", "Drone"].flatMap(t => of(t, "cargo")).concat(end.filter(t => t[0] === "Augment" && t[4] === "cargo").map(t => nameOf("Augment", t[1])))),
            group("Crew", crew.map(t => pic("Crew", t[1], "system", nameOf("Crew", t[1])))))));
    } else if (r.weapons) {
        out.push(section("Final weapons", "From the notes.", weapons(r)));
    }
    if (r.sectors) {
        const bars = (key, what) => columns(r.sectors.map(s => ({ value: s[key] || 0, name: String(s.n), tip: [`${num(s[key] || 0)} ${what}`, `Sector ${s.n}: ${data.sectors[s.t] || "unknown"}`] })), 180, `${what} by sector`);
        out.push(el("div", { class: "two" }, section("Scrap by sector", null, bars("scrap", "scrap")), section("Damage by sector", null, bars("dmg", "damage"))));
        const res = r.sectors.some(s => s.res);
        out.push(section("Sectors", null, table([
            { title: "", show: s => num(s.n), cls: "day" }, { title: "Sector", text: true, show: s => data.sectors[s.t] || "Unknown" },
            { title: "Beacons", show: s => num(s.b) }, { title: "Scrap", show: s => num(s.scrap || 0) },
            { title: "Spent", show: s => num(s.spent || 0), wide: true }, r.shops && { title: "Stores", show: s => num(s.stores || 0), wide: true },
            { title: "Damage", show: s => num(s.dmg || 0) }, { title: "Repaired", show: s => num(s.repair || 0), wide: true },
            { title: "Hull", tip: "Left at the end of the sector", show: s => num(s.hull), wide: true },
            res && { title: "Fuel", tip: "Left at the end of the sector", show: s => num(s.res && s.res[2]), wide: true }, res && { title: "Missiles", tip: "Left at the end of the sector", show: s => num(s.res && s.res[5]), wide: true },
            res && { title: "Drones", tip: "Drone parts left at the end of the sector", show: s => num(s.res && s.res[8]), wide: true }
        ].filter(Boolean), r.sectors, { key: "none" })));
    } else {
        out.push(el("p", { class: "sub" }, "No log for this run."));
    }
    if (r.things && r.things.length)
        out.push(section("Acquired", null, table(thingColumns(r), r.things.filter(t => t[2] > 0), { key: "none" })));
    if (r.systems && r.systems.length)
        out.push(section("Systems", "Levels are only logged once upgraded.", table([
            { title: "System", text: true, show: s => el("span", { class: "withpic" }, pic("System", s[0], "system"), nameOf("System", s[0])) },
            { title: "From", text: true, show: s => s[2] === "start" ? "Start" : `${s[2] === "bought" ? "Store" : "Event"}, sector ${sectorNo(r, s[1])}` },
            { title: "Level", tip: "At the end of the run", show: s => s[4] ? num(s[4]) : "–" }], r.systems, { key: "none" })));
    return out;
}

const sectorNo = (r, place) => (r.sectors[place - 1] || { n: "?" }).n;
function thingColumns(r) {
    const fates = { used: "Equipped", cargo: "Cargo", sold: "Sold", lost: "Lost", died: "Died", left: "Dismissed" };
    return [
        { title: "", text: true, show: t => pic(t[0], t[1], t[0] === "Crew" ? "system" : "item") },
        { title: "Name", text: true, show: t => nameOf(t[0], t[1]) },
        { title: "From", text: true, show: t => `${t[3] === "bought" ? "Store" : "Event"}, sector ${sectorNo(r, t[2])}` },
        { title: "Fate", text: true, show: t => t[0] === "Crew" && ["used", "cargo", ""].includes(t[4]) ? "Kept" : (fates[t[4]] || "") + (t[5] ? `, sector ${sectorNo(r, t[5])}` : "") }
    ];
}

function items(runs) {
    const kinds = [["Weapon", "Weapons"], ["Drone", "Drones"], ["Augment", "Augments"]];
    const type = (kinds.find(k => k[0] === state.params.kind) || kinds[0])[0], title = kinds.find(k => k[0] === type)[1];
    const s = Stats.items(data, runs, type);
    return [el("section", {}, el("div", { class: "head" }, el("h2", {}, title), el("div", { class: "right switch", role: "group", "aria-label": "Kind of item" },
        kinds.map(([k, t]) => el("a", { href: link("items", { kind: k, sort: "" }), "aria-current": k === type ? "true" : undefined }, t)))),
        el("p", { class: "sub" }, `${count(s.logged, "run")} with item logs.`, type === "Weapon" && ` Kept: ${count(s.ended, "run")}, including notes.`,
            s.rate !== null && ` Overall winrate ${pct(s.rate)}.`),
        el("div", { class: "more" }, s.list.length ? table([
            { id: "name", title: "Name", text: true, by: i => nameOf(type, i.id), show: i => el("a", { class: "withpic", href: link("runs", { item: `${type}/${i.id}` }) }, pic(type, i.id, "item"), nameOf(type, i.id)) },
            { id: "found", title: "Found", tip: "In events", by: i => i.found, show: i => num(i.found) },
            { id: "bought", title: "Bought", tip: "In stores", by: i => i.bought, show: i => num(i.bought), wide: true },
            { id: "sold", title: "Sold", by: i => i.sold, show: i => num(i.sold), wide: true },
            { id: "had", title: "Runs", tip: "Runs that had it at any time", by: i => i.had, show: i => num(i.had), wide: true },
            { id: "end", title: "Kept", tip: "Runs that ended with it", by: i => i.end, show: i => num(i.end) },
            { id: "rate", title: "Winrate", tip: "Of runs that ended with it", by: i => i.rate, show: i => rate(i.rate) }
        ], s.list, { sort: "-end" }) : el("p", { class: "empty" }, "No items logged in these runs.")),
        el("p", { class: "sub more" }, "Older logs miss some purchases and sales."))];
}

function systems(runs) {
    const s = Stats.systems(data, runs);
    return [section("Systems", s.logged ? `Logged since December 2026: ${count(s.logged, "run")}.` : null, s.list.length ? table([
        { id: "name", title: "System", text: true, by: x => nameOf("System", x.id), show: x => el("span", { class: "withpic" }, pic("System", x.id, "system"), nameOf("System", x.id)) },
        { id: "start", title: "Starting", tip: "Runs that started with it", by: x => x.start, show: x => num(x.start) },
        { id: "bought", title: "Bought", by: x => x.bought, show: x => num(x.bought) },
        { id: "found", title: "Found", tip: "From an event", by: x => x.found, show: x => num(x.found), wide: true },
        { id: "up", title: "Upgraded", by: x => x.upgraded, show: x => num(x.upgraded) },
        { id: "level", title: "Level", tip: "Average final level, if upgraded", by: x => x.level.avg, show: x => num(x.level.avg, 1) },
        { id: "rate", title: "Winrate", tip: "Of runs that had it", by: x => x.wins / x.runs, show: x => rate(x.wins / x.runs) }
    ], s.list, { sort: "-bought" }) : el("p", { class: "empty" }, "Only logged since December 2026."))];
}

function sectors(runs) {
    const names = { even: "Normalized scrap", scrap: "Scrap", beacons: "Beacons", items: "Items", dmg: "Damage", free: "Item value", stores: "Stores", fuel: "Fuel", missiles: "Missiles", drones: "Drone parts" };
    const about = { even: "Normalized to sector 5.", items: "Found, not bought.", free: "Found, not bought.", fuel: "Gained minus used.", missiles: "Gained.", drones: "Gained." };
    const by = state.params.by === "n" ? "n" : "type", m = names[state.params.of] ? state.params.of : by === "n" ? "scrap" : "even";
    const all = Stats.sectors(runs, by), rows = all.filter(s => s[m].n);
    const max = Math.max(...rows.map(s => s[m].max), 1), min = Math.min(...rows.map(s => s[m].min), 0);
    const digits = m === "scrap" || m === "even" || m === "free" ? 0 : 1;
    const pick = (label, key, list, now) => el("div", { class: "switch", role: "group", "aria-label": label },
        list.map(([k, t]) => el("a", { href: link("sectors", { [key]: k }), "aria-current": k === now ? "true" : undefined }, t)));
    const total = rows.reduce((a, s) => a + s[m].n, 0);
    return [el("section", {}, el("div", { class: "head" }, el("h2", {}, `${names[m]} by sector ${by === "n" ? "number" : "type"}`),
        el("div", { class: "right" }, pick("Group by", "by", [["type", "Sector type"], ["n", "Sector number"]], by))),
        pick("What", "of", Object.entries(names), m),
        el("p", { class: "sub more" }, [about[m], `${count(total, "completed sector")}.`].filter(Boolean).join(" ")),
        rows.length ? table([
            { id: "name", title: "Sector", text: true, by: s => by === "n" ? s.key : data.sectors[s.key] || s.key,
              show: s => by === "n" ? `Sector ${s.key}` : el("a", { href: link("runs", { sector: s.key }) }, data.sectors[s.key] || s.key) },
            { id: "count", title: "Seen", by: s => s[m].n, show: s => num(s[m].n), wide: true },
            { title: "", text: true, show: s => range(s[m], min, max) },
            { id: "min", title: "Min", by: s => s[m].min, show: s => num(s[m].min), wide: true },
            { id: "median", title: "Median", by: s => s[m].median, show: s => brief(s[m].median) },
            { id: "avg", title: "Avg", by: s => s[m].avg, show: s => num(s[m].avg, digits) },
            { id: "max", title: "Max", by: s => s[m].max, show: s => num(s[m].max), wide: true }
        ], rows, { sort: by === "n" ? "name" : "-avg" }) : el("p", { class: "empty" }, "Not recorded in these runs."))];
}

/* ---------- The address ---------- */

// Such as #/runs?ship=PLAYER_SHIP_HARD&last=100
let state = { page: "", arg: "", params: {} };

function read() {
    const [path, query] = location.hash.replace(/^#\/?/, "").split("?");
    const [page, arg] = path.split("/");
    state = { page, arg, params: Object.fromEntries(new URLSearchParams(query || "")) };
}

function address(page, params) {
    const q = new URLSearchParams(Object.entries(params).filter(([, v]) => v !== "" && v !== undefined && v !== null)).toString().replace(/%2F/g, "/");
    return `#/${page}${q ? "?" + q : ""}`;
}

// Keeps which runs are chosen, unless it's for all of them
function link(page, params, fresh) {
    const kept = fresh ? {} : page === state.page ? { ...state.params } : Object.fromEntries(FILTERS.filter(k => state.params[k]).map(k => [k, state.params[k]]));
    return address(page, { ...kept, ...params });
}
const runLink = r => `#/run/${r.i + 1}`;

// quiet: only the address changes
function setParams(params, quiet) {
    const where = address(state.page + (state.arg ? "/" + state.arg : ""), { ...state.params, ...params });
    if (quiet) {
        history.replaceState(null, "", where);
        read();
    } else {
        location.hash = where;
    }
}

const filtered = () => FILTERS.some(k => state.params[k]);

/* ---------- Which runs ---------- */

function drawFilters() {
    const box = $("filters"), p = state.params, focus = document.activeElement && box.contains(document.activeElement) ? document.activeElement.id : null;
    box.hidden = state.page === "run";
    if (box.hidden)
        return;
    const choose = (key, label, options) => el("label", { for: "f-" + key }, label,
        el("select", { id: "f-" + key, onchange: e => setParams({ [key]: e.target.value }) },
            options.map(([v, t]) => el("option", { value: v, selected: (p[key] || "") === v }, t))));
    const day = (key, label) => el("label", { for: "f-" + key }, label, el("input", { id: "f-" + key, type: "date", value: p[key], onchange: e => setParams({ [key]: e.target.value }) }));
    const chip = (key, text) => p[key] && el("button", { type: "button", class: "chip", "aria-label": `Remove: ${text}`, onclick: () => setParams({ [key]: "" }) }, text + "  ✕");
    const last = [["", "All runs"], ["20", "Last 20"], ["50", "Last 50"], ["100", "Last 100"], ["200", "Last 200"]];
    if (p.last && !last.some(x => x[0] === p.last))
        last.push([p.last, `Last ${p.last}`]);
    box.replaceChildren(...[
        choose("last", "Runs", last), day("from", "From"), day("to", "To"),
        choose("ship", "Ship", [["", "All ships"], ...data.ships]),
        choose("result", "Result", [["", "Won and lost"], ["won", "Won"], ["lost", "Lost"]]),
        el("label", { for: "f-q" }, "Search", el("input", { id: "f-q", type: "search", placeholder: "Name, notes, weapon", value: p.q,
            oninput: e => { setParams({ q: e.target.value }, true); draw(); } })),
        chip("streak", `Streak ${p.streak}`), p.item && chip("item", `Kept: ${nameOf(...p.item.split("/"))}`), p.sector && chip("sector", `Sector: ${data.sectors[p.sector] || p.sector}`),
        filtered() && el("button", { type: "button", class: "plain", onclick: () => setParams(Object.fromEntries(FILTERS.map(k => [k, ""]))) }, "Reset"),
        el("span", { class: "count", id: "count", "aria-live": "polite" })
    ].filter(Boolean));
    if (focus && $(focus))
        $(focus).focus();
}

/* ---------- Drawing ---------- */

const DRAW = { "": overview, ships, runs: runsPage, run: () => oneRun(+state.arg - 1), items, systems, sectors };

function draw() {
    const page = DRAW[state.page] || overview, runs = Stats.filter(data, state.params);
    hideTip();
    drawn.length = 0;
    const none = !runs.length && page !== runsPage && page !== DRAW.run && !(page === ships && state.params.ship) && page !== overview;
    $("main").replaceChildren(...(none ? [el("p", { class: "empty" }, "No matching runs.")] : page(runs)).filter(Boolean));
    drawn.forEach(go => go());
    if ($("count"))
        $("count").textContent = filtered() ? `${num(runs.length)} of ${count(data.runs.length, "run")}` : count(runs.length, "run");
}

function show() {
    const was = state.page + "/" + state.arg;
    read();
    const now = state.page === "run" ? "runs" : DRAW[state.page] ? state.page : "";
    $("nav").replaceChildren(...PAGES.map(([id, title]) => el("a", { href: link(id, {}), "aria-current": id === now ? "page" : undefined }, title)));
    const title = state.page === "run" && data.runs[+state.arg - 1] ? data.runs[+state.arg - 1].name : state.page === "ships" && state.params.ship ? data.labels[state.params.ship] : (PAGES.find(p => p[0] === now) || PAGES[0])[1];
    document.title = `${title} - ${TITLE}`;
    drawFilters();
    draw();
    if (was !== state.page + "/" + state.arg)
        scrollTo(0, 0);
}

let width = 0;
new ResizeObserver(() => {
    if (width !== $("main").clientWidth) {
        width = $("main").clientWidth;
        drawn.forEach(go => go());
    }
}).observe($("main"));
addEventListener("hashchange", show);
addEventListener("keydown", e => { if (e.key === "Escape") hideTip(); });
$("foot").textContent = `Images are from FTL: Faster Than Light by Subset Games. Made with Subspace, ${data.made}.`;
show();
})();
