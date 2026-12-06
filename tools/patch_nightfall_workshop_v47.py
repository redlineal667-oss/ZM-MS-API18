#!/usr/bin/env python3
"""Patch an existing ZM.MS NIGHTFALL Workshop addon source without deleting other panels.
Usage: python tools/patch_nightfall_workshop_v47.py "C:/SteamLibrary/.../content/csgo_addons/zm_ms_nightfall"
Re-run safe: does not append the CSS block twice.
"""
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

CSS_MARK = "/* ZMMS_NIGHTFALL_V47_KEYBOARD_AND_HUD */"
CSS_EXTRA = CSS_MARK + r"""
.zm-item.kb-selected, .zm-item.kb-selected:hover, .zm-item.kb-selected:focus {
    background-color:#155a35f8; border-left:3px solid #59ec91;
    border-right:1px solid #2faf64; box-shadow:fill #2eab6d66 0px 0px 6px 0px;
}
.zm-item.kb-selected .zm-item-text { color:#eafff0; padding-left:16px; }
.zm-option-pointer { visibility:collapse; width:18px; height:100%; horizontal-align:left;
    vertical-align:center; font-size:13px; color:#75ffa9; text-align:center; }
.zm-item.kb-selected .zm-option-pointer { visibility:visible; }
.zm-footer { padding:3px 4px; }
.zm-control { width:45px; margin-right:1px; border:1px solid #56605e; }
.zm-control Label { font-size:10px; color:#d5f2e1; }
.zm-control:hover, .zm-control:focus { background-color:#254b38; border:1px solid #62ce94; }
.zm-home { background-color:#1b3d2d; border:1px solid #3b9563; }
.zm-exit { background-color:#57272b; border:1px solid #aa5454; }
.zm-team-count { visibility:collapse; width:238px; height:29px; horizontal-align:center;
    vertical-align:top; margin-top:76px; background-color:#131d27eb; border:1px solid #446477;
    border-left:2px solid #6bb4ff; padding:4px 8px; z-index:105; }
.zm-team-count.visible { visibility:visible; }
.zm-team-count-text { width:100%; height:100%; vertical-align:center; text-align:center;
    color:#d7eefa; font-size:11px; font-weight:bold; }
.zm-winner-root { visibility:collapse; width:264px; height:48px; horizontal-align:center;
    vertical-align:center; margin-bottom:180px; background-color:#171d1ef2;
    border:2px solid #778e8c; z-index:150; }
.zm-winner-root.visible { visibility:visible; }
.zm-winner-root.zombie-win { background-color:#2b1018f2; border:2px solid #cf5050; }
.zm-winner-root.human-win { background-color:#10273af2; border:2px solid #65b5f5; }
.zm-winner-text { width:100%; height:100%; vertical-align:center; text-align:center;
    font-size:23px; font-weight:bold; color:#e7f1f2; }
.zm-winner-root.zombie-win .zm-winner-text { color:#ff676f; }
.zm-winner-root.human-win .zm-winner-text { color:#9ad9ff; }
.zm-infected-root { visibility:collapse; width:240px; height:34px; horizontal-align:center;
    vertical-align:center; margin-top:105px; background-color:#2b1018ed;
    border-left:3px solid #ff505d; z-index:151; }
.zm-infected-root.visible { visibility:visible; }
.zm-infected-text { width:100%; height:100%; text-align:center; vertical-align:center;
    color:#ff858a; font-size:16px; font-weight:bold; }
.zm-overlay-stack { width:148px; height:52px; horizontal-align:center;
    vertical-align:bottom; margin-bottom:254px; }
.zm-overlay-hit { width:100%; height:40px; padding:3px 7px; }
.zm-hit-track { width:100%; height:7px; }
.zm-health-label, .zm-damage-label { width:100%; height:12px; font-size:10px; }
.zm-damage-popup { width:86px; height:19px; margin-top:79px; }
.zm-damage-popup-text { font-size:12px; }
.zm-compact-countdown { width:194px; height:25px; margin-bottom:175px; }
.zm-compact-text { font-size:12px; }
.zm-screen.menu-open .zm-team-count,
.zm-screen.menu-open .zm-winner-root,
.zm-screen.menu-open .zm-infected-root,
.zm-screen.menu-open .zm-compact-countdown { visibility:collapse; }
.zm-wallet-root { visibility:collapse; }
"""

def patch(addon):
    xml = addon / "panorama/layout/custom_game/zm_ms/nightfall_menu.xml"
    css = addon / "panorama/styles/custom_game/zm_ms/nightfall_menu.css"
    if not xml.is_file() or not css.is_file():
        raise FileNotFoundError("Need original NIGHTFALL layout and styles under " + str(addon))
    text = xml.read_text(encoding="utf-8")
    if "id=\"NightfallScreen\"" not in text or "id=\"OptionButton1\"" not in text:
        raise ValueError("Unexpected NIGHTFALL layout: refusing to modify unrelated files")
    # CS2 resourcecompiler rejects an ID attribute on root itself.
    if '<root id=' in text:
        raise ValueError("Root has an id. Remove it and put NightfallScreen on a child Panel.")
    text = text.replace('text="INFECTION IN 10s"', 'text="{s:countdown}"')
    for number in range(1, 5):
        tag = '<Button id="OptionButton%d" class="zm-item">' % number
        child = '<Label id="OptionPointer%d" text="▶" class="zm-option-pointer" hittest="false" />' % number
        if child not in text:
            if tag not in text:
                raise ValueError("Missing " + tag)
            text = text.replace(tag,tag+"\n            "+child)
    text=text.replace('text="E ↵"','text="E ✓"').replace('text="R ↻"','text="R ✕"')
    blocks = '''
    <Panel id="TeamCountRoot" class="zm-team-count" hittest="false">
      <Label id="TeamCountText" text="{s:teamCount}" class="zm-team-count-text" hittest="false" />
    </Panel>
    <Panel id="WinnerRoot" class="zm-winner-root" hittest="false">
      <Label id="WinnerText" text="{s:winnerText}" class="zm-winner-text" hittest="false" />
    </Panel>
    <Panel id="InfectedRoot" class="zm-infected-root" hittest="false">
      <Label id="InfectedText" text="YOU ARE INFECTED" class="zm-infected-text" hittest="false" />
    </Panel>
    '''
    marker='<Panel id="CompactCountdownRoot"'
    if 'id="TeamCountRoot"' not in text:
        if marker not in text: raise ValueError("Missing countdown panel")
        text=text.replace(marker, blocks+"\n    "+marker,1)
    # The base-game HUD renders money, never a duplicate Workshop wallet.
    import re
    text=re.sub(r'\s*<!-- NIGHTFALL_V466: bottom-left CUSTOM MONEY WALLET.*?</Panel>', '',text,flags=re.S)
    # CS2 resourcecompiler prohibits an id on the top-level Panel.  The
    # NightfallScreen ID must remain on its child: the native plugin
    # addresses this exact ID when setting menu-open classes.
    tree = ET.fromstring(text)
    top_panels = [panel for panel in tree if panel.tag == "Panel"]
    if len(top_panels) != 1:
        raise ValueError("Expected one top-level Workshop Panel")
    if "id" in top_panels[0].attrib:
        if top_panels[0].get("id") != "NightfallScreen":
            raise ValueError("Unknown root Panel ID: refusing to edit")
        original = '<Panel id="NightfallScreen" class="zm-screen" hittest="false">'
        suffix = '  </Panel>\n</root>'
        if text.count(original) != 1 or suffix not in text:
            raise ValueError("Unexpected NightfallScreen XML: cannot safely wrap root")
        text = text.replace(original,
            '<Panel class="nightfall-host" hittest="false">\n'
            '    <Panel id="NightfallScreen" class="zm-screen" hittest="false">', 1)
        last = text.rfind(suffix)
        text = text[:last] + '    </Panel>\n  </Panel>\n</root>' + text[last + len(suffix):]
    tree = ET.fromstring(text)
    assert tree.find("Panel") is not None
    assert "id" not in tree.find("Panel").attrib, "root Panel must be anonymous"
    assert tree.find("Panel/Panel").get("id") == "NightfallScreen"
    ids = [element.get("id") for element in tree.iter() if element.get("id")]
    if len(set(ids)) != len(ids):
        raise ValueError("Duplicate Panorama Panel ID")

    xml.write_text(text,encoding="utf-8")
    style=css.read_text(encoding="utf-8")
    if CSS_MARK in style:
        style=style[:style.index(CSS_MARK)]
    if ".nightfall-host {" not in style:
        style = ".nightfall-host { width:100%; height:100%; }\n" + style
    css.write_text(style.rstrip()+"\n\n"+CSS_EXTRA,encoding="utf-8")
    print("Patched:",xml,"\nPatched:",css)
    print("Next: compile in CS2 Workshop Tools, then publish to your existing Workshop item.")

if __name__=="__main__":
    if len(sys.argv)!=2:
        raise SystemExit("Usage: python patch_nightfall_workshop_v47.py <existing_addon_content_folder>")
    patch(Path(sys.argv[1]))