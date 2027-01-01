// What the pages show, calculated from the runs in data.js. Nothing in here knows about the page.
"use strict";

const Stats = (() => {
    const FACTOR = [1, 1.25, 1.5];          // of the score, by difficulty
    const ATEND = ["used", "cargo"];        // what became of things that were there at the end

    // Adds to each run what several pages need
    function prepare(data) {
        const labels = Object.fromEntries(data.ships);
        const same = sameThings(data);
        const runs = data.runs.map((r, i) => {
            const run = { ...r, i, won: r.end === "won" };
            run.label = labels[r.ship] || r.ship;
            run.score = Math.floor((r.scrap + r.beacons * 10 + r.ships * 20) * (FACTOR[r.diff] || 1));
            run.free = r.value ?? r.free ?? null;      // what was recorded counts more than what was typed
            run.dmg = r.dmg ?? (r.sectors ? 0 : null); // older ones have none because it wasn't recorded
            run.things = r.things && r.things.map(([type, id, ...rest]) => [type, same[`${type}/${id}`] || id, ...rest]);
            run.noted = r.noted && r.noted.map(id => same["Weapon/" + id] || id);
            // weapons at the end, from the log, or else from what was typed in the notes
            run.weapons = run.things ? run.things.filter(t => t[0] === "Weapon" && ATEND.includes(t[4])).map(t => t[1]) : run.noted || null;
            run.typed = !r.things && !!r.noted;
            return run;
        });
        return { ...data, labels, runs, streaks: streaks(runs, data.reset) };
    }

    // Some ships start with a weapon of their own that differs from the one of the same name only in its price
    function sameThings(data) {
        const first = {}, same = {};
        for (const key of Object.keys(data.names).sort((a, b) => a.length - b.length || (a < b ? -1 : 1))) {
            const [type, id] = key.split("/"), name = `${type}/${data.names[key].t}`;
            if (type === "Ship")
                continue;
            first[name] = first[name] || id;
            same[key] = first[name];
        }
        return same;
    }

    // All streaks in order. Each has the places of its first run and the one that ended it, or of the last one.
    function streaks(runs, resetLast) {
        const list = [];
        let now = { from: 0, to: 0, wins: 0, ships: new Set(), cycles: 0, end: "now" };
        const finish = (end, to) => {
            if (to >= now.from)
                list.push({ ...now, to, end });
            now = { from: to + 1, to: to + 1, wins: 0, ships: new Set(), cycles: 0, end: "now" };
        };
        for (const r of runs) {
            if (r.reset)
                finish("reset", r.i - 1);
            if (!r.won) {
                finish("lost", r.i);
                continue;
            }
            now.wins++;
            now.ships.add(r.ship);
            if (now.ships.size === 28) {
                now.cycles++;
                now.ships = new Set();
            }
        }
        if (resetLast)
            finish("reset", runs.length - 1);
        finish("now", runs.length - 1);
        return list.map((s, n) => ({ ...s, n }));
    }

    // FTL multiplies the scrap of a reward by this. The sectors count from 0, one more on easy and one less on hard.
    // Amounts that an event has fixed don't grow, but they are the smaller part.
    const scrapLevel = (n, diff) => 15 + 6 * Math.max(0, n - 1 + (diff === 0 ? 1 : diff === 2 ? -1 : 0));
    const LEVEL = { n: 5, diff: 2 };    // what scrap is converted to, to compare it

    const sum = list => list.reduce((a, b) => a + b, 0);

    // Leaves out what isn't known
    function summary(values) {
        const known = values.filter(v => v !== null && v !== undefined).sort((a, b) => a - b), n = known.length;
        if (!n)
            return { n, min: null, low: null, median: null, avg: null, high: null, max: null, values: known };
        return { n, min: known[0], low: quantile(known, .25), median: quantile(known, .5), avg: sum(known) / n,
                 high: quantile(known, .75), max: known[n - 1], values: known };
    }

    // Of numbers in order; between two of them if it falls there
    function quantile(list, part) {
        const at = (list.length - 1) * part, i = Math.floor(at);
        return i + 1 < list.length ? list[i] + (list[i + 1] - list[i]) * (at - i) : list[i];
    }

    // How common values are at so many places from the least to the most, as a smooth curve that is 1 at its peak
    // @param span From the least to the most of all that it's compared with
    function density(s, places, span) {
        const spread = Math.sqrt(sum(s.values.map(v => (v - s.avg) ** 2)) / s.n) || 1, middle = (s.high - s.low) / 1.34 || spread;
        const width = Math.max(span / 120, .7 * Math.min(spread, middle) * s.n ** -.2, span < 60 ? .6 : 0);   // small ones are whole numbers
        const list = Array.from({ length: places }, (_, i) => {
            const at = s.min + (s.max - s.min) * (i + .5) / places;
            return sum(s.values.map(v => Math.exp(-.5 * ((at - v) / width) ** 2)));
        });
        const most = Math.max(...list);
        return list.map(v => most ? v / most : 0);
    }

    function record(runs) {
        const wins = runs.filter(r => r.won).length;
        return { runs: runs.length, wins, rate: runs.length ? wins / runs.length : null };
    }

    // Winrate over the last so many runs, at each run from the one on that has as many before it
    function trend(runs, window) {
        const points = [];
        let wins = 0;
        runs.forEach((r, i) => {
            wins += r.won;
            if (i >= window)
                wins -= runs[i - window].won;
            if (i >= window - 1)
                points.push({ run: r, rate: wins / window });
        });
        return points;
    }

    // Averages are of the runs that were won, as one that ended early says nothing about the ship
    function ship(runs) {
        const won = runs.filter(r => r.won);
        const of = key => summary(won.map(r => r[key]));
        return { ...record(runs), scrap: of("scrap"), free: of("free"), beacons: of("beacons"), ships: of("ships"),
                 score: of("score"), dmg: of("dmg"), min: of("min"), most: summary(runs.map(r => r.scrap)).max };
    }

    function byShip(data, runs) {
        return data.ships.map(([id, label]) => ({ id, label, ...ship(runs.filter(r => r.ship === id)) }));
    }

    // Weapons, drones, augments, or crew. Found, bought and so on are of the runs that have things in their log.
    function items(data, runs, type) {
        const logged = runs.filter(r => r.things);
        const ended = runs.filter(r => r.things || (type === "Weapon" && r.noted));
        const all = new Map();
        const get = id => {
            if (!all.has(id))
                all.set(id, { id, start: 0, found: 0, bought: 0, sold: 0, had: new Set(), end: new Set() });
            return all.get(id);
        };
        for (const r of logged) {
            for (const [kind, id, , from, fate] of r.things) {
                if (kind !== type)
                    continue;
                const it = get(id);
                it[from]++;
                it.sold += fate === "sold";
                it.had.add(r);
                if (ATEND.includes(fate))
                    it.end.add(r);
            }
        }
        if (type === "Weapon") {
            for (const r of ended.filter(x => x.typed))
                for (const id of r.noted) {
                    get(id).had.add(r);
                    get(id).end.add(r);
                }
        }
        const list = [...all.values()].map(it => ({
            ...it, had: it.had.size, end: it.end.size, wins: [...it.end].filter(r => r.won).length
        }));
        for (const it of list)
            it.rate = it.end ? it.wins / it.end : null;
        return { list, logged: logged.length, ended: ended.length, rate: record(ended).rate };
    }

    function systems(data, runs) {
        const logged = runs.filter(r => r.systems);
        const all = new Map();
        for (const r of logged) {
            for (const [id, , from, , level] of r.systems) {
                if (!all.has(id))
                    all.set(id, { id, start: 0, found: 0, bought: 0, upgraded: 0, levels: [], runs: 0, wins: 0 });
                const s = all.get(id);
                s[from]++;
                s.runs++;
                s.wins += r.won;
                if (level) {
                    s.upgraded++;
                    s.levels.push(level);
                }
            }
        }
        return { list: [...all.values()].map(s => ({ ...s, level: summary(s.levels) })), logged: logged.length };
    }

    // Sectors that were seen from beginning to end: not the one in which a run was lost, nor the first one of a log that
    // starts in the middle of it
    function wholeSectors(runs) {
        const list = [];
        for (const r of runs) {
            (r.sectors || []).forEach((s, i) => {
                if (!s.t || (!r.won && i === r.sectors.length - 1) || (i === 0 && s.hull === undefined))
                    return;
                const found = r.things ? r.things.filter(t => t[0] !== "Crew" && t[2] === i + 1 && t[3] === "found").length : null;
                list.push({
                    run: r, type: s.t, n: s.n, beacons: s.b, scrap: s.scrap || 0,
                    even: (s.scrap || 0) * scrapLevel(LEVEL.n, LEVEL.diff) / scrapLevel(s.n, r.diff), dmg: s.dmg || 0, items: found,
                    free: r.value === undefined ? null : s.free || 0, stores: r.shops ? s.stores || 0 : null,
                    fuel: s.res ? s.res[0] - s.res[1] : null, missiles: s.res ? s.res[3] : null, drones: s.res ? s.res[6] : null
                });
            });
        }
        return list;
    }

    const MEASURES = ["even", "scrap", "beacons", "dmg", "items", "free", "stores", "fuel", "missiles", "drones"];

    function sectors(runs, by) {
        const groups = new Map();
        for (const s of wholeSectors(runs)) {
            if (!groups.has(s[by]))
                groups.set(s[by], []);
            groups.get(s[by]).push(s);
        }
        return [...groups].map(([key, list]) => ({
            key, count: list.length, ...Object.fromEntries(MEASURES.map(m => [m, summary(list.map(s => s[m]))]))
        }));
    }

    // Which runs are wanted; f has strings as in the address
    function filter(data, f) {
        const text = (f.q || "").trim().toLowerCase();
        const streak = f.streak ? data.streaks[+f.streak - 1] : null;
        let list = data.runs.filter(r =>
            (!f.ship || r.ship === f.ship) &&
            (!f.result || r.won === (f.result === "won")) &&
            (!f.from || r.day >= f.from) && (!f.to || r.day <= f.to) &&
            (!streak || (r.i >= streak.from && r.i <= streak.to)) &&
            (!f.sector || (r.sectors || []).some(s => s.t === f.sector)) &&
            (!f.item || endedWith(r, f.item)) &&
            (!text || words(data, r).includes(text)));
        if (+f.last > 0)
            list = list.slice(-f.last);
        return list;
    }

    function endedWith(r, item) {
        const [type, id] = item.split("/");
        if (r.typed)
            return type === "Weapon" && r.weapons.includes(id);
        return (r.things || []).some(t => t[0] === type && t[1] === id && ATEND.includes(t[4]));
    }

    function words(data, r) {
        const names = (r.weapons || []).map(id => (data.names["Weapon/" + id] || { t: id }).t);
        return [r.label, r.name, r.day, r.notes || "", ...names].join("\n").toLowerCase();
    }

    return { prepare, summary, density, record, trend, ship, byShip, items, systems, sectors, filter, ATEND, MEASURES };
})();

if (typeof module !== "undefined")
    module.exports = Stats;
