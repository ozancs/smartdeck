const studioPages = [
  {
    "name": "After Effects",
    "color": "#bdb3fd",
    "keys": [
      {
        "name": "Selection",
        "path": "M5 3l14 10-7 1-3 7z",
        "win": "V",
        "mac": "V"
      },
      {
        "name": "Hand",
        "path": "M5 12l4 3V6a1 1 0 012 0v5-7a1 1 0 012 0v7-6a1 1 0 012 0v7-4a1 1 0 012 0v7c0 7-9 8-12-3z",
        "win": "H",
        "mac": "H"
      },
      {
        "name": "Zoom",
        "path": "M16 16l5 5 M18 10a8 8 0 11-16 0 8 8 0 0116 0z M6 10h8m-4-4v8",
        "win": "Z",
        "mac": "Z"
      },
      {
        "name": "Anchor Point",
        "path": "M12 2v5m0 10v5M2 12h5m10 0h5 M18 12a6 6 0 11-12 0 6 6 0 0112 0z",
        "win": "Y",
        "mac": "Y"
      },
      {
        "name": "Shape",
        "path": "M4 4h16v16H4z",
        "win": "Q",
        "mac": "Q"
      },
      {
        "name": "Preview",
        "path": "M6 3l15 9-15 9z",
        "win": "SPACE",
        "mac": "SPACE"
      }
    ]
  },
  {
    "name": "Premiere Pro",
    "color": "#a5c7ff",
    "keys": [
      {
        "name": "Razor Tool",
        "path": "M2 14L14 2l8 8L10 22l-3-3 2-2-2-2-2 2z M10 14l4-4",
        "win": "C",
        "mac": "C"
      },
      {
        "name": "Mark In",
        "path": "M15 3H8v18h7",
        "win": "I",
        "mac": "I"
      },
      {
        "name": "Mark Out",
        "path": "M9 3h7v18H9",
        "win": "O",
        "mac": "O"
      },
      {
        "name": "Add Edit",
        "path": "M2 8h7m6 0h7M2 16h7m6 0h7M12 2v20",
        "win": "CTRL+K",
        "mac": "GUI+K"
      },
      {
        "name": "Play / Stop",
        "path": "M2 4l10 8-10 8z M15 6h7v12h-7z",
        "win": "SPACE",
        "mac": "SPACE"
      },
      {
        "name": "Export",
        "path": "M3 14v7h18v-7 M12 16V2 M7 7l5-5 5 5",
        "win": "CTRL+M",
        "mac": "GUI+M"
      }
    ]
  },
  {
    "name": "OBS Studio",
    "color": "#a9d5bd",
    "keys": [
      {
        "name": "Record",
        "path": "M19 12a7 7 0 11-14 0 7 7 0 0114 0z",
        "win": "OBS_RECORD",
        "mac": "OBS_RECORD"
      },
      {
        "name": "Stream",
        "path": "M3 5a11 11 0 000 14m4-11a6 6 0 000 8m10-8a6 6 0 010 8m4-11a11 11 0 010 14 M13 12a1 1 0 11-2 0 1 1 0 012 0z",
        "win": "OBS_STREAM",
        "mac": "OBS_STREAM"
      },
      {
        "name": "Mute Mic",
        "path": "M3 3l18 18M9 6V5a3 3 0 016 0v6m3 1a6 6 0 01-1 3m-2 2a6 6 0 01-9-5m6 6v4m-4 0h8",
        "win": "CTRL+M",
        "mac": "GUI+M"
      },
      {
        "name": "Scene 1",
        "path": "M3 4h18v16H3z M10 10l2-2v8",
        "win": "F1",
        "mac": "F1"
      },
      {
        "name": "Scene 2",
        "path": "M3 4h18v16H3z M9 10q2-4 5-1 1 2-5 6h6",
        "win": "F2",
        "mac": "F2"
      },
      {
        "name": "Studio Mode",
        "path": "M2 5h20v14H2z M12 5v14",
        "win": "CTRL+ALT+M",
        "mac": "GUI+OPT+M"
      }
    ]
  }
];

function studioStarterDeck() {
  const mac = /mac/i.test(navigator.platform);
  return {
    pageCount: studioPages.length, grid: {cols:3, rows:2}, deviceName:'SmartDeck',
    pageNames: studioPages.map(page => page.name),
    pages: studioPages.map(page => page.keys.map(key => {
      const svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="-5 -5 34 34"><path d="' +
        key.path + '" stroke="' + page.color + '" fill="none" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/></svg>';
      return {type:'key', combo:mac ? key.mac : key.win, label:'', iconTitle:key.name,
        icon:'data:image/svg+xml;base64,'+btoa(svg), btnBgColor:'#24282e'};
    }))
  };
}

document.getElementById('addStudioPages').onclick = () => {
  const example = studioStarterDeck();
  const capacity = GRID_ROWS * GRID_COLS;
  const first = cfg.pageCount;
  example.pages.forEach((keys,index) => {
    for (let offset = 0; offset < keys.length; offset += capacity) {
      const page = keys.slice(offset,offset + capacity);
      while (page.length < capacity) page.push(emptyBtn());
      cfg.pages.push(page);
      cfg.pageNames.push(example.pageNames[index] + (offset ? ' ' + (1 + offset / capacity) : ''));
    }
  });
  cfg.pageCount = cfg.pages.length;
  currentPage = first;
  drawGrid();
  renderPageBar();
  saveConfig();
};
