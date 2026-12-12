"use strict";

const content = document.querySelector("#content");
const rail = document.querySelector("#orbital-rail");
const navButtons = [...document.querySelectorAll(".orbit-nav button")];
const music = document.querySelector("#music");
const storageKey = "astral-v39-orbit-design";
const accents = {
    crimson: { label: "Crimson", ink: "#f15b6c" },
    frost: { label: "Frost", ink: "#86ccd8" },
    lilac: { label: "Lilac", ink: "#b6a0fa" },
    amber: { label: "Amber", ink: "#e6ad6b" }
};
const markerStyles = { cross: "Cross", dot: "Dot", ring: "Ring", diamond: "Diamond" };

const defaults = Object.freeze({
    grid: true, center: true, frame: true, scale: 110, opacity: 88,
    marker: "cross", accent: "crimson", contrast: false, motion: true,
    clock: true, density: "comfortable", uiSounds: false, soundVolume: 60,
    musicVolume: 60, logoScale: 100, logoOpacity: 100, category: "Weapon", finishes: Object.freeze({})
});

const skinCatalog = {
    Weapon: { icon: "diamond", samples: [
        ["Graphite", "#777d8b", "Common"], ["Vermilion", "#bf5666", "Epic"],
        ["Frostline", "#80aab6", "Legendary"], ["Obsidian", "#c7a47f", "Mythic"]
    ] },
    Character: { icon: "person", samples: [
        ["Ash", "#7c7e8b", "Common"], ["Blackout", "#615b81", "Epic"],
        ["Night Courier", "#ab6b83", "Legendary"]
    ] },
    Watch: { icon: "watch", samples: [
        ["Slate Dial", "#82899c", "Common"], ["Redline", "#c75c6a", "Epic"],
        ["After Hours", "#b59264", "Legendary"]
    ] },
    Deadbox: { icon: "box", samples: [
        ["Field Case", "#7c8f96", "Common"], ["Carbon Case", "#7e74a1", "Epic"],
        ["Ember Case", "#c06554", "Legendary"]
    ] },
    Plane: { icon: "plane", samples: [
        ["Fog", "#8996a2", "Common"], ["Night Flight", "#7473ab", "Epic"],
        ["Solar Flare", "#be774f", "Legendary"]
    ] },
    Snowboard: { icon: "board", samples: [
        ["Powder", "#a6b6bc", "Common"], ["Glacier", "#669ba9", "Epic"],
        ["Nocturne", "#927cb6", "Legendary"]
    ] },
    Camo: { icon: "tiles", samples: [
        ["Default", "#747580"], ["Ash Weave", "#969094"],
        ["Ember Weave", "#ab5465"], ["Tundra", "#7f9caa"], ["Sandstone", "#af9176"]
    ] }
};

function loadProfile() {
    const profile = { ...defaults, finishes: {} };
    try {
        const stored = JSON.parse(localStorage.getItem(storageKey));
        if (!stored || typeof stored !== "object") return profile;
        for (const [key, value] of Object.entries(defaults)) {
            if (typeof value === "boolean" && typeof stored[key] === "boolean")
                profile[key] = stored[key];
        }
        const numericBounds = [
            ["scale", 65, 155], ["opacity", 20, 100], ["soundVolume", 0, 100],
            ["musicVolume", 0, 100], ["logoScale", 75, 120], ["logoOpacity", 40, 100]
        ];
        for (const [key, min, max] of numericBounds) {
            if (Number.isFinite(stored[key])) profile[key] = Math.min(max, Math.max(min, Math.round(stored[key])));
        }
        if (Object.hasOwn(accents, stored.accent)) profile.accent = stored.accent;
        if (Object.hasOwn(markerStyles, stored.marker)) profile.marker = stored.marker;
        if (stored.density === "compact") profile.density = "compact";
        if (Object.hasOwn(skinCatalog, stored.category)) profile.category = stored.category;
        for (const [category, { samples }] of Object.entries(skinCatalog)) {
            const value = stored.finishes?.[category];
            if (samples.some(([name]) => name === value)) profile.finishes[category] = value;
        }
    } catch {
        // The preview stays usable when storage is disabled or its data is invalid.
    }
    return profile;
}

let profile = loadProfile();
let page = "display";
let categoryOpen = true;
let minimized = false;
let trackIndex = -1;
let trackUrl = "";
let tracks = [];
let mediaError = "";
let audioContext;
let lastHover = "";
let paintRequest = 0;
let stageObserver;

function drawIcon(canvas, name) {
    const ctx = canvas.getContext("2d");
    ctx.scale(2, 2);
    ctx.strokeStyle = "#f0edef";
    ctx.lineWidth = 1.55;
    ctx.lineCap = "round";
    ctx.lineJoin = "round";
    const path = (...points) => {
        ctx.beginPath();
        points.forEach(([x, y], i) => i ? ctx.lineTo(x, y) : ctx.moveTo(x, y));
        ctx.stroke();
    };
    const disc = (x, y, r) => {
        ctx.beginPath();
        ctx.arc(x, y, r, 0, Math.PI * 2);
        ctx.stroke();
    };
    const rect = (x, y, w, h, rad = 2) => {
        ctx.beginPath();
        ctx.roundRect(x, y, w, h, rad);
        ctx.stroke();
    };
    switch (name) {
        case "home":
            path([3, 11], [12, 3.5], [21, 11], [19, 11], [19, 21], [14.5, 21], [14.5, 15], [9.5, 15], [9.5, 21], [5, 21], [5, 11], [3, 11]);
            break;
        case "eye":
            ctx.beginPath();
            ctx.moveTo(2, 12);
            ctx.quadraticCurveTo(12, -1, 22, 12);
            ctx.quadraticCurveTo(12, 25, 2, 12);
            ctx.stroke();
            disc(12, 12, 3.2);
            break;
        case "layers":
            path([2.5, 8], [12, 2.8], [21.5, 8], [12, 13.4], [2.5, 8]);
            path([2.5, 12.4], [12, 17.8], [21.5, 12.4]);
            path([2.5, 16.7], [12, 22], [21.5, 16.7]);
            break;
        case "audio":
            [6, 9, 12, 15, 18].forEach((x, i) => {
                const height = [5, 11, 18, 11, 5][i];
                path([x, 12 - height / 2], [x, 12 + height / 2]);
            });
            break;
        case "settings":
            path([3, 6], [8, 6]); disc(10.5, 6, 2.5); path([13, 6], [21, 6]);
            path([3, 12], [15, 12]); disc(17.5, 12, 2.5); path([20, 12], [21, 12]);
            path([3, 18], [5, 18]); disc(7.5, 18, 2.5); path([10, 18], [21, 18]);
            break;
        case "save":
            path([4, 4], [16.5, 4], [20, 7.5], [20, 20], [4, 20], [4, 4]);
            path([8, 4], [8, 9], [15, 9], [15, 4]);
            path([8, 20], [8, 13], [16, 13], [16, 20]);
            break;
        case "chevron":
            path([6, 9], [12, 15], [18, 9]);
            break;
        case "minus":
            path([5, 12], [19, 12]);
            break;
        case "expand":
            path([4, 9], [4, 4], [9, 4]); path([15, 4], [20, 4], [20, 9]);
            path([20, 15], [20, 20], [15, 20]); path([9, 20], [4, 20], [4, 15]);
            break;
        case "diamond":
            path([12, 3], [21, 12], [12, 21], [3, 12], [12, 3]);
            break;
        case "person":
            disc(12, 7, 3.5);
            ctx.beginPath(); ctx.arc(12, 19, 6.4, Math.PI, 0); ctx.stroke();
            break;
        case "watch":
            rect(6, 5.5, 12, 13, 4);
            path([9, 3], [15, 3]); path([9, 21], [15, 21]);
            path([12, 8.5], [12, 12], [14.5, 13.6]);
            break;
        case "box":
            path([3, 7], [12, 3], [21, 7], [21, 17], [12, 21], [3, 17], [3, 7], [12, 11], [21, 7]);
            path([12, 11], [12, 21]);
            break;
        case "plane":
            path([2.5, 13], [9, 10], [11, 3], [13, 3], [15, 10], [21.5, 13], [21.5, 15], [14, 14], [14, 18], [16, 20], [12, 19], [8, 20], [10, 18], [10, 14], [2.5, 15], [2.5, 13]);
            break;
        case "board":
            ctx.translate(12, 12); ctx.rotate(.65); rect(-3, -10, 6, 20, 3);
            path([-3, -3], [3, -3]); path([-3, 3], [3, 3]);
            break;
        case "tiles":
            [[3, 3], [13, 3], [3, 13], [13, 13]].forEach(([x, y]) => rect(x, y, 7, 7, 1.5));
            break;
        case "play":
            path([7, 4], [19, 12], [7, 20], [7, 4]);
            break;
        case "pause":
            path([8, 5], [8, 19]); path([16, 5], [16, 19]);
            break;
        case "previous":
            path([6, 5], [6, 19]); path([18, 5], [8, 12], [18, 19], [18, 5]);
            break;
        case "next":
            path([18, 5], [18, 19]); path([6, 5], [16, 12], [6, 19], [6, 5]);
            break;
        case "plus":
            path([5, 12], [19, 12]); path([12, 5], [12, 19]);
            break;
    }
}

function paintIcons(root = document) {
    for (const icon of root.querySelectorAll("i[data-icon]")) {
        if (icon.firstChild && icon.dataset.drawn === icon.dataset.icon) continue;
        const canvas = document.createElement("canvas");
        canvas.width = 48;
        canvas.height = 48;
        canvas.setAttribute("aria-hidden", "true");
        drawIcon(canvas, icon.dataset.icon);
        icon.setAttribute("aria-hidden", "true");
        icon.replaceChildren(canvas);
        icon.dataset.drawn = icon.dataset.icon;
    }
}

function fitCanvas(canvas) {
    const width = canvas.clientWidth;
    const height = canvas.clientHeight;
    if (!width || !height) return null;
    const density = Math.min(2, window.devicePixelRatio || 1);
    canvas.width = Math.round(width * density);
    canvas.height = Math.round(height * density);
    const ctx = canvas.getContext("2d");
    ctx.scale(density, density);
    return { ctx, width, height };
}

function paintOrbit() {
    const bounds = fitCanvas(rail);
    if (!bounds) return;
    const { ctx, width, height } = bounds;
    const drawHeight = Math.min(height, 800);
    const yOffset = (height - drawHeight) / 2;
    ctx.translate(0, yOffset);
    ctx.scale(width / 360, drawHeight / 670);
    const center = { x: 452, y: 337 };
    const outer = 323, inner = 219;
    const ink = accents[profile.accent].ink;
    const point = (radius, angle) => [center.x - radius * Math.cos(angle), center.y + radius * Math.sin(angle)];

    function arc(radius, from, to, move = true) {
        const count = Math.max(6, Math.ceil(Math.abs(to - from) * 65));
        for (let i = 0; i <= count; i++) {
            const position = point(radius, from + (to - from) * i / count);
            if (i === 0 && move) ctx.moveTo(...position);
            else ctx.lineTo(...position);
        }
    }

    const rim = ctx.createLinearGradient(0, 0, 0, 670);
    rim.addColorStop(0, "#66646f00");
    rim.addColorStop(.14, "#a8a3b0a0");
    rim.addColorStop(.46, "#f3edf1b7");
    rim.addColorStop(.87, "#aaa5b176");
    rim.addColorStop(1, "#77717e00");
    ctx.beginPath();
    arc(outer + 18, -1.55, 1.55);
    ctx.strokeStyle = "#b0a7b548";
    ctx.lineWidth = .6;
    ctx.stroke();
    ctx.beginPath();
    arc(outer + 8, -1.64, 1.64);
    ctx.strokeStyle = rim;
    ctx.lineWidth = 1.45;
    ctx.stroke();
    for (let j = -21; j <= 21; j++) {
        const angle = j / 20;
        ctx.beginPath();
        ctx.moveTo(...point(outer + 11, angle));
        ctx.lineTo(...point(outer + (j % 5 ? 15 : 20), angle));
        ctx.strokeStyle = j % 5 ? "#ded6dc42" : "#e8e1e7a2";
        ctx.lineWidth = .72;
        ctx.stroke();
    }
    for (const angle of [-1.06, 1.04]) {
        const [x, y] = point(outer + 8, angle);
        ctx.save();
        ctx.shadowColor = "#f3ebeb";
        ctx.shadowBlur = 10;
        ctx.fillStyle = "#f3ebeb";
        ctx.beginPath();
        ctx.arc(x, y, 2.75, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
    }

    navButtons.forEach((button, i) => {
        const a = (i - 2) * .433;
        const active = button.dataset.page === page;
        const hover = button.dataset.page === lastHover;
        const [x, y] = point((outer + inner) / 2, a);
        button.style.left = x / 360 * width + "px";
        button.style.top = y / 670 * drawHeight + yOffset + "px";
        ctx.beginPath();
        arc(outer, a - .204, a + .204);
        arc(inner, a + .204, a - .204, false);
        ctx.closePath();
        const fill = ctx.createLinearGradient(x - 65, y - 25, x + 70, y + 35);
        if (active) {
            fill.addColorStop(0, ink + "47");
            fill.addColorStop(1, "#24151bed");
        } else {
            fill.addColorStop(0, hover ? "#2f2a34d5" : "#1d1c21c9");
            fill.addColorStop(1, "#111114f5");
        }
        ctx.fillStyle = fill;
        ctx.fill();
        ctx.save();
        ctx.strokeStyle = active ? ink : hover ? "#8b828f" : "#49454f";
        ctx.lineWidth = active ? 1.3 : .65;
        if (active) {
            ctx.shadowColor = ink + "a0";
            ctx.shadowBlur = 13;
        }
        ctx.stroke();
        ctx.restore();
    });
}

function paintMarker() {
    const canvas = content.querySelector("#marker-stage");
    if (!canvas) return;
    const bounds = fitCanvas(canvas);
    if (!bounds) return;
    const { ctx, width, height } = bounds;
    const x = width / 2, y = height / 2;
    const radius = Math.min(width, height) * .275 * profile.scale / 100;
    const accent = accents[profile.accent].ink;
    ctx.globalAlpha = profile.opacity / 100;
    if (profile.grid) {
        ctx.lineWidth = .6;
        for (let i = -Math.ceil(x / 24); i <= x / 24; i++) {
            ctx.strokeStyle = i === 0 ? "#908a9d6e" : "#78748024";
            ctx.beginPath(); ctx.moveTo(x + i * 24, 0); ctx.lineTo(x + i * 24, height); ctx.stroke();
        }
        for (let i = -Math.ceil(y / 24); i <= y / 24; i++) {
            ctx.strokeStyle = i === 0 ? "#908a9d6e" : "#78748024";
            ctx.beginPath(); ctx.moveTo(0, y + i * 24); ctx.lineTo(width, y + i * 24); ctx.stroke();
        }
        ctx.strokeStyle = "#aea5b786";
        ctx.setLineDash([2, 5]);
        ctx.beginPath(); ctx.arc(x, y, radius * 1.14, 0, Math.PI * 2); ctx.stroke();
        ctx.setLineDash([]);
        ctx.lineWidth = 1;
        for (let i = 0; i < 4; i++) {
            const a = i * Math.PI / 2;
            const offset = radius * 1.2;
            ctx.beginPath();
            ctx.moveTo(x + Math.cos(a) * offset, y + Math.sin(a) * offset);
            ctx.lineTo(x + Math.cos(a) * (offset + 10), y + Math.sin(a) * (offset + 10));
            ctx.stroke();
        }
    }
    if (profile.frame) {
        ctx.strokeStyle = "#f0eceb";
        ctx.lineWidth = 1.5;
        ctx.lineJoin = "round";
        const offset = radius * .7, arm = radius * .23;
        for (const sx of [-1, 1]) {
            for (const sy of [-1, 1]) {
                ctx.beginPath();
                ctx.moveTo(x + sx * (offset - arm), y + sy * offset);
                ctx.lineTo(x + sx * offset, y + sy * offset);
                ctx.lineTo(x + sx * offset, y + sy * (offset - arm));
                ctx.stroke();
            }
        }
    }
    if (profile.center) {
        ctx.strokeStyle = accent;
        ctx.fillStyle = accent;
        ctx.shadowColor = accent;
        ctx.shadowBlur = 7;
        ctx.lineWidth = 1.4;
        const r = Math.max(5, radius * .18);
        ctx.beginPath();
        if (profile.marker === "cross") {
            ctx.moveTo(x - r, y); ctx.lineTo(x + r, y);
            ctx.moveTo(x, y - r); ctx.lineTo(x, y + r);
        } else if (profile.marker === "diamond") {
            ctx.moveTo(x, y - r); ctx.lineTo(x + r, y);
            ctx.lineTo(x, y + r); ctx.lineTo(x - r, y); ctx.closePath();
        } else {
            ctx.arc(x, y, profile.marker === "dot" ? r / 2 : r, 0, Math.PI * 2);
        }
        if (profile.marker === "dot") ctx.fill();
        else ctx.stroke();
    }
    content.querySelector("#preview-scale").textContent = "Scale " + profile.scale + "%";
}

function queuePaint() {
    if (paintRequest) return;
    paintRequest = requestAnimationFrame(() => {
        paintRequest = 0;
        paintOrbit();
        paintMarker();
    });
}

function heading(title, description) {
    return `<header class="section-head">
        <div><h1>${title}</h1><p class="section-caption">${description}</p></div>
        <span class="head-stripes" aria-hidden="true"></span>
    </header>`;
}

function toggle(key, name, description) {
    return `<div class="control-row">
        <label for="switch-${key}">
            <span class="control-label" id="label-${key}">${name}</span>
            <span class="control-hint" id="hint-${key}">${description}</span>
        </label>
        <button id="switch-${key}" type="button" role="switch" data-toggle="${key}" class="switch" aria-checked="${profile[key]}" aria-labelledby="label-${key}" aria-describedby="hint-${key}"></button>
    </div>`;
}

function range(key, name, min, max) {
    return `<div class="range-row">
        <label class="range-label" for="range-${key}">${name}</label>
        <output for="range-${key}">${profile[key]}%</output>
        <input id="range-${key}" type="range" data-range="${key}" min="${min}" max="${max}" value="${profile[key]}">
    </div>`;
}

function select(key, name, options) {
    return `<div class="select-row">
        <label for="select-${key}">${name}</label>
        <span class="select-wrap">
            <select id="select-${key}" data-select="${key}">
                ${Object.entries(options).map(([value, label]) => `<option value="${value}" ${profile[key] === value ? "selected" : ""}>${label}</option>`).join("")}
            </select>
            <i data-icon="chevron"></i>
        </span>
    </div>`;
}

function displayPage() {
    return heading("Display", "Preview guides and interface accents") + `<div class="panel-grid">
        <section class="control-column" aria-label="Preview controls">
            ${toggle("grid", "Grid guides", "Show the alignment grid")}
            ${toggle("center", "Center mark", "Add a reference point in the preview")}
            ${toggle("frame", "Corner frame", "Draw brackets around the center")}
            <div class="range-group">
                ${range("scale", "Preview scale", 65, 155)}
                ${range("opacity", "Preview opacity", 20, 100)}
            </div>
        </section>
        <section class="panel preview-panel" aria-label="Display preview">
            <div class="stage">
                <div class="stage-label">Live preview</div>
                <canvas id="marker-stage" aria-label="Display sample"></canvas>
                <span class="stage-value" id="preview-scale">Scale ${profile.scale}%</span>
            </div>
            ${select("marker", "Marker style", markerStyles)}
            ${select("accent", "Accent", Object.fromEntries(Object.entries(accents).map(([key, value]) => [key, value.label])))}
        </section>
    </div>`;
}

function overviewPage() {
    return heading("Overview", "Astral V39 interface") + `<div class="panel-grid">
        <div class="control-column">
            <button class="panel overview-card" data-open="display" type="button"><i data-icon="eye"></i><strong>Display</strong><span>Preview the HUD and change its accent</span></button>
            <button class="panel overview-card" data-open="skins" type="button"><i data-icon="layers"></i><strong>Skins</strong><span>Browse sample finishes by category</span></button>
            <button class="panel overview-card" data-open="audio" type="button"><i data-icon="audio"></i><strong>Audio</strong><span>Play local music and adjust UI sounds</span></button>
        </div>
        <div class="panel overview-graphic" aria-hidden="true"><div class="wordmark">SHAI <span class="brand-slash">/</span> <span>ORBIT</span></div></div>
    </div>`;
}

function skinsPage() {
    const categories = Object.entries(skinCatalog).map(([name, category]) =>
        `<button class="category-button" type="button" data-category="${name}" aria-pressed="${profile.category === name}"><i data-icon="${category.icon}"></i>${name}</button>`).join("");
    return heading("Skins", "Browse and preview cosmetic finishes") + `
        <nav class="category-tray" id="skin-categories" aria-label="Skin categories" ${categoryOpen ? "" : "hidden"}>${categories}</nav>
        <div class="panel-grid">
            <section class="panel catalog" aria-label="Cosmetic catalog">
                <div class="category-disclosure">
                    <h2 id="category-heading">${profile.category}</h2>
                    <button class="ghost-button" type="button" id="toggle-categories" data-action="categories" aria-controls="skin-categories" aria-expanded="${categoryOpen}">${categoryOpen ? "Hide categories" : "Show categories"}</button>
                </div>
                <div class="catalog-filters" id="catalog-filters">
                    <input class="search" id="skin-search" type="search" aria-label="Search finishes" placeholder="Search finishes">
                    <span class="select-wrap">
                        <select id="tier-filter" aria-label="Rarity">
                            <option value="">All tiers</option>
                            <option>Mythic</option>
                            <option>Legendary</option>
                            <option>Epic</option>
                            <option>Common</option>
                        </select>
                        <i data-icon="chevron"></i>
                    </span>
                </div>
                <div class="skin-list" id="skin-list"></div>
            </section>
            <section class="panel skin-figure" aria-label="Finish preview">
                <div class="stage">
                    <div class="stage-label">Material preview</div>
                    <div class="material-sample" id="skin-sample" aria-hidden="true"></div>
                </div>
                <h2 id="finish-name"></h2>
                <p>Preview catalog with sample designs</p>
            </section>
        </div>`;
}

function audioPage() {
    return heading("Audio", "Local music and interface sounds") + `<div class="panel-grid">
        <section class="control-column" aria-label="Sound effects">
            ${toggle("uiSounds", "UI sounds", "Play a cue when you use a control")}
            <div class="range-group">${range("soundVolume", "Effects volume", 0, 100)}</div>
            <div><button class="ghost-button" data-action="sample-sound" type="button"><i data-icon="audio"></i>Play sample</button></div>
        </section>
        <section class="panel" aria-label="Local music player">
            <div class="panel-title-row">
                <h2 class="panel-heading">Music player</h2>
                <label class="action-button"><i data-icon="plus"></i>Add tracks
                    <input type="file" id="track-files" multiple accept="audio/*,.mp3,.m4a,.ogg,.opus,.flac,.wav">
                </label>
            </div>
            <p class="panel-copy" id="track-status"></p>
            <div class="playlist" id="playlist"></div>
            <div class="transport">
                <div class="transport-controls">
                    <button type="button" class="icon-button" data-action="previous" aria-label="Previous track"><i data-icon="previous"></i></button>
                    <button type="button" class="icon-button" data-action="play" aria-label="Play"><i data-icon="play"></i></button>
                    <button type="button" class="icon-button" data-action="next" aria-label="Next track"><i data-icon="next"></i></button>
                </div>
                <time id="track-timer">0:00 / 0:00</time>
                <input type="range" id="track-time" aria-label="Seek in track" min="0" max="0" value="0" step=".1">
            </div>
            <div class="range-group">${range("musicVolume", "Music volume", 0, 100)}</div>
        </section>
    </div>`;
}

function settingsPage() {
    return heading("Settings", "Layout and local profile") + `<div class="panel-grid">
        <section class="control-column" aria-label="Interface preferences">
            ${toggle("contrast", "High contrast", "Strengthen text and panel borders")}
            ${toggle("motion", "Interface motion", "Animate switches and focus changes")}
            ${toggle("clock", "Show local time", "Display a clock in the footer")}
        </section>
        <section class="panel settings-panel" aria-label="Profile preferences">
            ${select("density", "Menu density", { comfortable: "Comfortable", compact: "Compact" })}
            <div class="range-group">
                ${range("logoScale", "Logo size", 75, 120)}
                ${range("logoOpacity", "Logo opacity", 40, 100)}
            </div>
            <h2 class="panel-heading">Local profile</h2>
            <p class="panel-copy">Save your preferences in this browser. Reset restores the original layout and colors.</p>
            <div class="panel-title-row">
                <button class="action-button" type="button" data-action="save"><i data-icon="save"></i>Save profile</button>
                <button class="ghost-button" type="button" data-action="reset">Reset defaults</button>
            </div>
        </section>
    </div>`;
}

const renderers = {
    overview: overviewPage, display: displayPage, skins: skinsPage, audio: audioPage, settings: settingsPage
};

function showPage(next, focusContent = false) {
    page = next;
    content.innerHTML = renderers[page]();
    for (const btn of navButtons) {
        if (btn.dataset.page === page) btn.setAttribute("aria-current", "page");
        else btn.removeAttribute("aria-current");
    }
    if (page === "skins") setCategory(profile.category);
    syncCategoryDisclosure();
    if (page === "audio") updatePlaylist();
    for (const slider of content.querySelectorAll("input[type=range]")) updateSlider(slider);
    paintIcons(content);
    stageObserver?.disconnect();
    const canvas = content.querySelector("#marker-stage");
    if (canvas) {
        stageObserver ||= new ResizeObserver(queuePaint);
        stageObserver.observe(canvas);
    }
    if (focusContent) content.focus();
    queuePaint();
}

function syncCategoryDisclosure() {
    const tray = document.querySelector("#skin-categories");
    const group = navButtons.find(btn => btn.dataset.page === "skins");
    group.setAttribute("aria-expanded", String(Boolean(tray && categoryOpen)));
    if (!tray) {
        group.removeAttribute("aria-controls");
        return;
    }
    group.setAttribute("aria-controls", tray.id);
    tray.hidden = !categoryOpen;
    const disclosure = document.querySelector("#toggle-categories");
    disclosure.setAttribute("aria-expanded", String(categoryOpen));
    disclosure.textContent = categoryOpen ? "Hide categories" : "Show categories";
}

function setCategory(category) {
    profile.category = category;
    document.querySelector("#category-heading").textContent = category;
    for (const button of content.querySelectorAll("button[data-category]"))
        button.setAttribute("aria-pressed", String(button.dataset.category === category));
    const filters = document.querySelector("#catalog-filters");
    filters.hidden = category === "Camo";
    filters.querySelector("input").value = "";
    filters.querySelector("select").value = "";
    updateCatalog();
}

function updateCatalog() {
    const { samples } = skinCatalog[profile.category];
    const query = document.querySelector("#skin-search").value.trim().toLowerCase();
    const tier = document.querySelector("#tier-filter").value;
    const active = samples.find(([name]) => name === profile.finishes[profile.category]) || samples[0];
    const visible = samples.filter(([name, , rarity]) => name.toLowerCase().includes(query) && (!tier || rarity === tier));
    const cards = visible.map(([name, color, rarity]) => `
        <button class="skin-card" type="button" data-finish="${name}" aria-pressed="${name === active[0]}">
            <span class="swatch" style="--skin-ink: ${color}" aria-hidden="true"></span>
            <span class="skin-card-name">${name}</span>${rarity ? `<span class="tier">${rarity}</span>` : ""}
        </button>`).join("");
    document.querySelector("#skin-list").innerHTML = cards || '<p class="panel-copy">No finishes match your filters.</p>';
    selectFinish(active[0]);
}

function selectFinish(name) {
    const sample = skinCatalog[profile.category].samples.find(([label]) => label === name);
    if (!sample) return;
    for (const button of content.querySelectorAll("button[data-finish]"))
        button.setAttribute("aria-pressed", String(button.dataset.finish === name));
    document.querySelector("#skin-sample").style.setProperty("--skin-ink", sample[1]);
    document.querySelector("#finish-name").textContent = name;
}

function updateSlider(input) {
    const min = Number(input.min), max = Number(input.max), value = Number(input.value);
    input.style.setProperty("--progress", (max > min ? (value - min) / (max - min) * 100 : 0) + "%");
    if (input.dataset.range) input.parentElement.querySelector("output").textContent = input.value + "%";
}

function applyProfile() {
    document.documentElement.style.setProperty("--accent", accents[profile.accent].ink);
    document.querySelector(".brand").style.setProperty("--logo-size", profile.logoScale / 100);
    document.querySelector(".brand").style.setProperty("--logo-opacity", profile.logoOpacity / 100);
    document.documentElement.dataset.contrast = profile.contrast;
    document.documentElement.dataset.motion = profile.motion;
    document.documentElement.dataset.density = profile.density;
    document.querySelector("#clock").hidden = !profile.clock;
    music.volume = profile.musicVolume / 100;
    queuePaint();
}

function profileMessage(message) {
    document.querySelector("#profile-message").textContent = message;
}

function dirty() {
    profileMessage("Unsaved preferences");
}

function saveProfile() {
    try {
        localStorage.setItem(storageKey, JSON.stringify(profile));
        profileMessage("Profile saved");
    } catch {
        profileMessage("Storage unavailable");
    }
}

function playCue(force = false) {
    if ((!force && !profile.uiSounds) || !profile.soundVolume || !window.AudioContext) return;
    try {
        audioContext ||= new AudioContext();
        if (audioContext.state === "suspended") audioContext.resume().catch(() => {});
        const oscillator = audioContext.createOscillator();
        const envelope = audioContext.createGain();
        const t = audioContext.currentTime;
        oscillator.type = "sine";
        oscillator.frequency.setValueAtTime(460, t);
        oscillator.frequency.exponentialRampToValueAtTime(240, t + .055);
        envelope.gain.setValueAtTime(.0001, t);
        envelope.gain.exponentialRampToValueAtTime(.085 * profile.soundVolume / 100, t + .008);
        envelope.gain.exponentialRampToValueAtTime(.0001, t + .068);
        oscillator.connect(envelope).connect(audioContext.destination);
        oscillator.start(t);
        oscillator.stop(t + .072);
        oscillator.onended = () => { oscillator.disconnect(); envelope.disconnect(); };
    } catch {
        // Audio availability varies by browser and output device.
    }
}

function timeLabel(seconds) {
    const t = Number.isFinite(seconds) ? Math.max(0, Math.floor(seconds)) : 0;
    return Math.floor(t / 60) + ":" + String(t % 60).padStart(2, "0");
}

function updateTransport() {
    const trackTime = document.querySelector("#track-time");
    if (!trackTime) return;
    const duration = Number.isFinite(music.duration) ? music.duration : 0;
    trackTime.max = duration;
    trackTime.value = music.currentTime || 0;
    trackTime.disabled = duration <= 0;
    updateSlider(trackTime);
    document.querySelector("#track-timer").textContent = timeLabel(music.currentTime) + " / " + timeLabel(duration);
    const button = content.querySelector('[data-action="play"]');
    const text = music.paused ? "Play" : "Pause";
    button.setAttribute("aria-label", text);
    button.querySelector("i").dataset.icon = text.toLowerCase();
    paintIcons(button);
    document.querySelector("#track-status").textContent =
        mediaError || (tracks[trackIndex]?.name ?? "Choose audio files from your device.");
}

function updatePlaylist() {
    const list = content.querySelector("#playlist");
    if (!list) return;
    const fragment = document.createDocumentFragment();
    tracks.forEach((file, index) => {
        const btn = document.createElement("button");
        btn.type = "button";
        btn.className = "track-button";
        btn.dataset.track = index;
        btn.setAttribute("aria-pressed", String(index === trackIndex));
        btn.textContent = file.name;
        fragment.append(btn);
    });
    list.replaceChildren(fragment);
    for (const btn of content.querySelectorAll(".transport-controls button"))
        btn.disabled = !tracks.length;
    updateTransport();
}

function requestPlayback() {
    music.play().catch(error => {
        if (error.name === "AbortError") return;
        mediaError = "This track could not be played. Try another file.";
        updateTransport();
    });
}

function loadTrack(index, autoplay = false) {
    if (!tracks.length) return;
    trackIndex = (index + tracks.length) % tracks.length;
    music.pause();
    if (trackUrl) URL.revokeObjectURL(trackUrl);
    trackUrl = URL.createObjectURL(tracks[trackIndex]);
    mediaError = "";
    music.src = trackUrl;
    if (autoplay) requestPlayback();
    updatePlaylist();
}

function setMinimized(next) {
    minimized = next;
    document.querySelector("#workspace").hidden = next;
    document.querySelector("#minimized-menu").hidden = !next;
    const button = document.querySelector("#minimize");
    const label = next ? "Restore menu" : "Minimize menu";
    button.setAttribute("aria-expanded", String(!next));
    button.setAttribute("aria-label", label);
    button.title = label;
    button.querySelector("i").dataset.icon = next ? "expand" : "minus";
    paintIcons(button);
    if (!next) queuePaint();
}

for (const button of navButtons) {
    button.addEventListener("pointerenter", () => { lastHover = button.dataset.page; queuePaint(); });
    button.addEventListener("pointerleave", () => { lastHover = ""; queuePaint(); });
    button.addEventListener("click", () => {
        playCue();
        if (button.dataset.page === "skins") {
            if (page === "skins") {
                categoryOpen = !categoryOpen;
                syncCategoryDisclosure();
                return;
            }
            categoryOpen = true;
        }
        showPage(button.dataset.page);
    });
}

content.addEventListener("click", event => {
    const button = event.target.closest("button");
    if (!button || button.disabled) return;
    const { toggle: key, open, category, finish, track, action } = button.dataset;
    if (key) {
        profile[key] = !profile[key];
        button.setAttribute("aria-checked", String(profile[key]));
        applyProfile();
        dirty();
    } else if (open) {
        if (open === "skins") categoryOpen = true;
        showPage(open, true);
    } else if (category) {
        setCategory(category);
        dirty();
    } else if (finish) {
        profile.finishes[profile.category] = finish;
        selectFinish(finish);
        dirty();
    } else if (track !== undefined) {
        loadTrack(Number(track), true);
    } else if (action === "categories") {
        categoryOpen = !categoryOpen;
        syncCategoryDisclosure();
    } else if (action === "save") {
        saveProfile();
    } else if (action === "reset") {
        profile = { ...defaults, finishes: {} };
        applyProfile();
        showPage(page, true);
        dirty();
    } else if (action === "sample-sound") {
        playCue(true);
        return;
    } else if (action === "play") {
        if (music.paused) requestPlayback();
        else music.pause();
    } else if (action === "previous" || action === "next") {
        loadTrack(trackIndex + (action === "previous" ? -1 : 1), true);
    }
    playCue();
});

content.addEventListener("input", event => {
    const input = event.target;
    if (input.dataset.range) {
        profile[input.dataset.range] = Number(input.value);
        updateSlider(input);
        applyProfile();
        dirty();
    } else if (input.id === "skin-search") {
        updateCatalog();
    } else if (input.id === "track-time") {
        music.currentTime = Number(input.value);
        updateSlider(input);
    }
});

content.addEventListener("change", event => {
    const input = event.target;
    if (input.dataset.select) {
        profile[input.dataset.select] = input.value;
        applyProfile();
        dirty();
        playCue();
    } else if (input.id === "tier-filter") {
        updateCatalog();
    } else if (input.id === "track-files" && input.files.length) {
        tracks.push(...input.files);
        if (trackIndex < 0) loadTrack(0);
        else updatePlaylist();
        input.value = "";
    }
});

for (const eventName of ["loadedmetadata", "timeupdate", "pause", "play"]) music.addEventListener(eventName, updateTransport);
music.addEventListener("ended", () => {
    if (trackIndex + 1 < tracks.length) loadTrack(trackIndex + 1, true);
    else updateTransport();
});
music.addEventListener("error", () => {
    if (!trackUrl) return;
    mediaError = "This track could not be played. Try another file.";
    updateTransport();
});
document.querySelector("#save").addEventListener("click", () => { saveProfile(); playCue(); });
document.querySelector("#minimize").addEventListener("click", () => setMinimized(!minimized));
document.querySelector("#restore").addEventListener("click", () => {
    setMinimized(false);
    document.querySelector("#minimize").focus();
});

function updateClock() {
    const now = new Date();
    const clock = document.querySelector("#clock");
    clock.dateTime = now.toISOString();
    clock.textContent = now.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit", hour12: false });
}
function updateResolution() {
    document.querySelector("#resolution").textContent = window.innerWidth + " × " + window.innerHeight;
    queuePaint();
}

new ResizeObserver(queuePaint).observe(rail);
window.addEventListener("resize", updateResolution);
updateClock();
setInterval(updateClock, 10000);
updateResolution();
paintIcons();
applyProfile();
showPage(page);
