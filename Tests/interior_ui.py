"""Playable release in the browser: ship tour (first-person walk through the fictional interior,
doors, stairs, panels, helm), the ship sailing on while the player walks, the emergent mode with
the Singularity engine (a fault with a cause and symptoms, diagnosed and repaired at a panel),
save and load of that state, FOV and mouse settings, the new menu entries. Screenshots go to
BuildLocal/interior-test-shots/ so running the test does not rewrite documented images. Headless
Chromium on Linux without a GPU (software WebGL)."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

root=Path(__file__).resolve().parents[1]
url=(root/'BuildLocal/Swina207.html').as_uri()
shot_dir=root/'BuildLocal'/'interior-test-shots'
shot_dir.mkdir(parents=True,exist_ok=True)
clock="""window.TEST_MODE=1;
let fire=null;
window.requestAnimationFrame=f=>{fire=f;return 1};
window.cancelAnimationFrame=()=>{fire=null};
window.framesFor=n=>{for(let i=0;i<n;i++)if(fire){const f=fire;fire=null;f(last+250);}};
"""
errors=[]
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM_PATH'),headless=True)
    page=browser.new_page(viewport={'width':1280,'height':720})
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.add_init_script(clock)
    page.goto(url)
    check=page.evaluate
    advance=lambda s: check('n=>framesFor(n)',round(4*s))
    def shot(name):
        check('draw()'); page.screenshot(path=str(shot_dir/name),type='jpeg',quality=82)

    # Menu entries of the playable release.
    check('showTitle()')
    for b in ['tFree','tNight','tStorm','tTour','tEmergent','tClassic','tCont','tSettings','tQuit']:
        assert check(f'!!el("{b}")'),b
    assert check('el("tClassic").textContent.startsWith("Cumowanie")')
    print('Main menu: free, night, storm, ship tour, emergent, docking, continue, settings, quit OK')

    # 1. Ship tour: start on the aft deck, ship under way on autopilot.
    check('launchMode("tour")'); advance(1)
    assert check('!!deck && roomOf(deck)===RoomAftDeck && bridge.autopilot===1 && sim.portCmd>0 && !mindOn')
    start=check('[sim.x,sim.y,sim.yaw]')
    shot('Spacer-poklad.jpg')
    # 2. Closed door stops the walker; E opens it; W walks into the corridor.
    page.keyboard.down('KeyW'); advance(4); page.keyboard.up('KeyW')
    assert check('deck.x<-7.4 && !insideShip()'),check('[deck.x,deck.y]')
    assert check('doorNear(deck)')==0
    page.keyboard.press('e'); advance(1)
    assert check('deck.open[0]===1')
    page.keyboard.down('KeyW'); advance(2); page.keyboard.up('KeyW')
    assert check('insideShip() && roomOf(deck)===RoomCorridor'),check('[deck.x,deck.y,roomOf(deck)]')
    assert check('sim.portCmd>0'),'W must walk, not change the engines'
    shot('Spacer-korytarz.jpg')
    print('Walk: closed door blocks, E opens, corridor reached; W does not touch the engines OK')
    # 3. Rooms (test setup places the walker; walking itself is covered by Tests/walk.cpp).
    for name,x,y,z,yaw,room in [('Spacer-mesa.jpg',-6.6,1.6,2.75,0,'RoomCrew'),('Spacer-techniczne.jpg',-0.6,-1.5,2.75,0,'RoomTechnical'),
                                ('Spacer-silownia.jpg',-4.5,-1.5,0.6,3.14159,'RoomEngines')]:
        check(f'deck=startWalk({x},{y},{z},{yaw})'); advance(.5)
        assert check(f'roomOf(deck)==={room} && insideShip()'),name
        shot(name)
    # 4. Stairs to the bridge by walking; the helm panel hands over to the bridge camera.
    check('deck=startWalk(1.0,0,DeckFloor,0)')
    page.keyboard.down('KeyW'); advance(2.4); page.keyboard.up('KeyW')
    assert check('roomOf(deck)===RoomBridge && Math.abs(deck.z-BridgeFloor)<1e-9'),check('[deck.x,deck.z,roomOf(deck)]')
    check('deck.yaw=0;deck.pitch=-.1'); shot('Spacer-mostek.jpg')
    check('deck=startWalk(6.6,0,BridgeFloor,0)'); advance(.25)
    page.keyboard.press('e'); advance(.5)
    assert check('deck===null && camera===4 && inBridge()')
    print('Crew room, technical room, engine room, stairs to the bridge and taking the helm OK')
    # 5. The ship kept sailing on autopilot while the player walked.
    end=check('[sim.x,sim.y,sim.yaw]')
    import math
    assert math.hypot(end[0]-start[0],end[1]-start[1])>20 and abs(end[2]-start[2])<0.05,(start,end)
    print('Ship sailed',round(math.hypot(end[0]-start[0],end[1]-start[1])),'m on autopilot while walking OK')

    # 6. Emergent mode: wait for a repairable fault, diagnose and repair it at its panel.
    check('launchMode("emergent")'); advance(.5)
    assert check('mindOn && camera===4')
    page.keyboard.press('h'); page.keyboard.press('h')   # time x20
    assert check('Math.hypot(sim.x-3900,sim.y+3400)<30')
    k=-1
    for i in range(400):
        advance(2)
        k=check('(()=>{for(let k=0;k<ShipKinds;k++)if(mind.severity[k]>0&&mind.seen[k]>0&&faultRoom(k)>0)return k;return -1})()')
        if k>=0: break
    assert k>=0,check('[mind.time,mind.starts,Array.from(mind.severity),sim.phase,factor]')
    assert check('sim.phase===Sailing')
    page.keyboard.press('h')   # back to x1
    room=check(f'faultRoom({k})')
    t=check('mind.time')
    check(f'deck=startWalk(PanelX[{room}],PanelY[{room}],PanelZ[{room}],{3.14159 if room==1 else 0})'); check('mindPanel=true'); advance(.5)
    page.keyboard.press('e'); advance(.25)
    assert check(f'mind.investigated[{k}]>0')
    shot('Emergent-diagnoza.jpg')
    page.keyboard.press('e'); advance(.25)
    assert check(f'life.repairKind==={k}')
    advance(7)
    assert check(f'mind.severity[{k}]===0 && mind.resolvedCount>=1 && life.repaired>=1'),check(f'[mind.severity[{k}],life.repairKind,life.repairLeft]')
    print('Emergent: fault',k,'seen by Resonance at',round(t),'s, diagnosed and repaired at panel',room,'OK')
    # Long play in the browser: 40 more minutes at x20 on autopilot with the patrol turns.
    check('deck=null'); page.keyboard.press('h'); page.keyboard.press('h')
    t0=check('sim.time'); advance(120); t1=check('sim.time')
    page.keyboard.press('h')
    assert check('sim.phase===Sailing') and t1-t0>2300,(t0,t1,check('sim.phase'))
    print('Long play: %.0f min more under way, phase Sailing, %d faults so far, %d decisions OK'%((t1-t0)/60,check('mind.starts'),check('mind.decisions')))
    check(f'deck=startWalk(PanelX[{room}],PanelY[{room}],PanelZ[{room}],0)')
    # 7. Save and load keep the Singularity state and the walker.
    snap=check('JSON.stringify(snapshotSave())')
    starts=check('mind.starts')
    check(f'launchCampaign(10,JSON.parse({snap!r}))'); advance(.25)
    assert check(f'mindOn && mind.starts==={starts} && !!deck && roomOf(deck)>=RoomCorridor && launch.mode==="emergent"')
    print('Save and load with Singularity state and walker OK')
    # 8. FOV and mouse sensitivity settings.
    check('settings.fov=90;draw()')
    f=check('window.lastCam.f')
    assert abs(f-1.0)<1e-6,f
    check('settings.fov=0;settings.mouse=2;draw()')
    yaw=check('deck.yaw')
    b=page.locator('#ocean').bounding_box()
    page.mouse.move(b['x']+600,b['y']+300); page.mouse.down(); page.mouse.move(b['x']+650,b['y']+300,steps=3); page.mouse.up()
    hit=check(f"(()=>{{const e=document.elementFromPoint({b['x']+600},{b['y']+300});return e.id||e.tagName}})()")
    d=(check('deck.yaw')-yaw-50*.004*2+math.pi)%(2*math.pi)-math.pi
    assert abs(d)<1e-9,(hit,yaw,check('deck.yaw'))
    print('FOV setting and mouse look sensitivity OK')
    browser.close()
assert not errors,errors
print('OK  interior, tour and emergent mode in the browser')
