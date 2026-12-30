#!/usr/bin/env python3
"""Static regression checks for Bad Thef Auto's browser game."""
from pathlib import Path
import re
import json

html = Path("index.html").read_text(encoding="utf-8")
readme = Path("README.md").read_text(encoding="utf-8")
scripts = re.findall(r"<script>(.*?)</script>", html, re.S)
assert scripts, "Game script is missing"
js = scripts[-1]

def require(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)
    print("PASS: " + message)

require('id="game"' in html and "getContext('webgl'" in js,
        "WebGL game canvas is present")
require('data-hero="0"' in html and 'data-hero="1"' in html and 'data-hero="2"' not in html,
        "Only Michael and Trevor are selectable")
require("function beginPrelude()" in js and "beginPrelude();" in js,
        "Prologue starts from the start button")
require("const objectives=[" in js and "const hints=[" in js,
        "Mission objective and hint sequences exist")
objectives = re.search(r"const objectives=\[(.*?)\];", js, re.S)
hints = re.search(r"const hints=\[(.*?)\];", js, re.S)
require(objectives and hints, "Mission sequences can be inspected")
objective_count = objectives.group(1).count("'") // 2
hint_count = hints.group(1).count("'") // 2
require(objective_count == 10 and hint_count == 10,
        "All ten prologue stages have matching objectives and hints")
for marker, label in [
    ("ТРЕВОР СТУЧИТ В ДВЕРЬ", "Trevor's service-door beat"),
    ("МАЙКЛ УСПОКАИВАЕТ РАБОТНИКОВ", "Michael's hostage-calming beat"),
    ("ТРЕВОР ОТБРАСЫВАЕТ ОХРАННИКА", "Trevor's guard takedown"),
    ("МАЙКЛ СВЯЗЫВАЕТ ОХРАННИКА", "Michael restrains the guard"),
    ("state.cashCollected=true", "Vault cash collection"),
    ("state.michaelMaskRemoved=true", "Michael's identity reveal"),
    ("state.backDoorBlown=true", "Rear exit blast"),
    ("state.brad.dead=true", "Prologue ending"),
    ("function enterVan()", "Getaway vehicle entry"),
]:
    require(marker in js, label + " is implemented")
require("function circleHitsBox(" in js and "function moveActor(" in js,
        "Player collision handling exists")
require("function updateNPC(" in js and "moveActor(npc" in js,
        "NPC movement uses collision handling")
require("function shootGuard()" in js and "id=\"shoot\"" in html,
        "Trevor's rescue action is wired")
require("function bindStick(" in js and "function bindHold(" in js,
        "Touch controls are wired")
require("setPointerCapture(pointer)" in js and "function bindTap(" in js and "pointercancel" in js,
        "Tap controls retain pointer capture and cancel cleanly")
require("function clearInputState()" in js and "document.hidden" in js and "window.addEventListener('blur',clearInputState)" in js,
        "Held controls reset when the app loses focus or is backgrounded")
require("function blockedVehicle(" in js and "circleHitsBox(x,z,radius,b)" in js,
        "Getaway van checks solid street obstacles")
require("if(!blockedVehicle(nx,v.z))" in js and "if(!blockedVehicle(v.x,nz))" in js,
        "Getaway van movement resolves collisions on both axes")
require("function blockedPolice(" in js and "if(!blockedPolice(policeX,p.z))" in js,
        "Police pursuit checks solid street obstacles and slides along blocked axes")
require("function choosePoliceHeading(" in js and "const offsets=[0,-.58,.58,-1.12,1.12]" in js and "if(blockedPolice(x,z))continue;" in js,
        "Police probes alternate steering angles to route around obstacles")
parked = re.search(r"const parkedTraffic=\\[(.*?)\\];", js, re.S)
require("function addParkedCar(" in js and parked and
        len(re.findall(r"^\\s*\\[", parked.group(1), re.M)) == 6 and
        "addParkedCar(car[0],car[1],car[2],car[3])" in js,
        "Six parked cars are built from real collision geometry")
require("crossStreetAsphalt" in js and "crosswalkStripe" in js and "trafficSignalHousing" in js,
        "Street has a perpendicular junction, marked crossings and traffic signals")
require("cityRoofPlantL" in js and "cityRoofPlantR" in js and "cityFacadeRibL" in js,
        "City blocks include rooftop structures and layered facade architecture")
require("cityShopGlassL" in js and "winLFrameTop" in js and "winRFrameTop" in js,
        "Street-level storefront glazing and framed building windows are present")
require('src="bankprops-data.js"' in html and "function addBankPropModels()" in js,
        "Original low-poly bank geometry is loaded into the WebGL scene")
require("raw.split(/\\r?\\n/)" in js and "line.split(/\\s+/)" in js,
        "OBJ parser splits source geometry into valid records")
require("ATMBody" in js and "TellerCounterBody" in js and "VaultDoorSteelDisk" in js and "vaultAssetObjects.length" in js,
        "Imported 3D props include teller counters, ATMs, benches, bank fixtures and a detailed vault door")
asset_source = Path("bankprops-data.js").read_text(encoding="utf-8")
asset_payload = asset_source.split("window.BANK_PROP_OBJ=", 1)[1].strip()
require(asset_payload.endswith(";"), "Packed 3D bank source asset is valid JavaScript data")
obj_source = json.loads(asset_payload[:-1])
obj_groups = re.findall(r"^o ", obj_source, re.M)
require(len(obj_groups) >= 90 and "o ATMBody" in obj_source and "o VaultDoorSteelDisk" in obj_source,
        "Packed bank kit contains the full grouped low-poly prop set")
require("const policeSpeed=dd>20?13.5:10.2" in js and "state.escapeTimer>2.8" in js,
        "Pursuit pressure and getaway completion conditions exist")
require("function exitVan(){if(!state.driving)return;if(state.stage===8)" in js,
        "Player cannot pause the active police chase by leaving the getaway van")
require("if(!blockedVehicle(nx,v.z))" in js and "if(!blockedVehicle(v.x,nz))" in js,
        "Getaway van movement resolves collisions on both axes")
require("Два игровых героя" in readme and "Брэд — сюжетный NPC" in readme,
        "README accurately describes the playable cast")
require(not re.search(r"ОСТАЛОСЬ\s*[:：]", html, re.I),
        "No remaining-police/enemy counter is shown")
print("Bad Thef Auto regression checks passed.")
