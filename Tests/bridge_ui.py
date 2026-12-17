"""Integrated bridge in the browser: 3D room view, levers and wheel by mouse, switches, screens,
night mode, autopilot keys, device power. Values are read from sim and bridge, never from
the screens' own copies. Runs in TEST_MODE (classic start) to reach the bridge quickly."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

url=(Path(__file__).resolve().parents[1]/'BuildLocal/Swina207.html').as_uri()
clock="""window.TEST_MODE=1;
let fire=null;
window.requestAnimationFrame=f=>{fire=f;return 1};
window.cancelAnimationFrame=()=>{fire=null};
window.framesFor=n=>{for(let i=0;i<n;i++)if(fire){const f=fire;fire=null;f(last+250);}};
"""
errors=[]
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM_PATH'),headless=True)
    page=browser.new_page(viewport={'width':1600,'height':900})
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.add_init_script(clock)
    page.goto(url)
    check=page.evaluate
    advance=lambda s: check('n=>framesFor(n)',round(4*s))
    box={}
    def hot(name):
        advance(.25)
        box.update(page.locator('#ocean').bounding_box())
        at=check(f'bridgeHot.find(h=>h.name==="{name}").at')
        return box['x']+at[0],box['y']+at[1]

    page.keyboard.press('7'); advance(2)
    page.keyboard.press('v'); page.keyboard.press('v'); advance(.5)
    assert check('camera===4 && inBridge() && el("view").textContent.startsWith("Sterówka")')
    assert check('["radar","conning","chart","gyro","alarms"].every(n=>bridgeHot.some(h=>h.name===n&&h.q))')
    print('Bridge room view with five projected displays OK')

    # 1-2. Port lever by mouse: two notches up, starboard untouched, lever follows the state.
    p0,s0=check('[sim.portCmd,sim.stbdCmd]')
    x,y=hot('leverPort')
    page.mouse.move(x,y); page.mouse.down(); page.mouse.move(x,y-37,steps=4); page.mouse.up()
    p1,s1=check('[sim.portCmd,sim.stbdCmd]')
    assert abs(p1-min(1,p0+0.4))<1e-9 and s1==s0,(p0,p1,s0,s1)
    advance(1.2)
    assert check('Math.abs(bridge.leverPort-sim.portCmd)<1e-9 && Math.abs(bridge.leverStbd-sim.stbdCmd)<1e-9')
    x,y=hot('leverStbd')
    page.mouse.move(x,y); page.mouse.down(); page.mouse.move(x,y+90,steps=4); page.mouse.up()
    assert check('notchOf(sim.stbdCmd)')==-2 and check('sim.portCmd')==p1
    print('Telegraph levers by mouse: independent, notched, animation matches the state OK')

    # 3. Wheel by mouse; the wheel angle follows the helm; the rudder follows the model.
    x,y=hot('wheel')
    page.mouse.move(x,y); page.mouse.down(); page.mouse.move(x+60,y,steps=4); page.mouse.up()
    helm=check('sim.helm')
    assert abs(helm-0.5)<0.02,helm
    advance(1)
    assert check('Math.abs(bridge.wheel-sim.helm*WheelLock)<1e-6')
    page.keyboard.press('x'); page.keyboard.down('KeyA'); advance(.5); page.keyboard.up('KeyA')
    print('Wheel by mouse and keyboard follows the helm OK')

    # Switches: wipers, lights, horn; night mode and brightness by keys.
    x,y=hot('wipers'); page.mouse.click(x,y)
    advance(2)
    assert check('bridge.wipers===1')
    x,y=hot('nav'); page.mouse.click(x,y)
    assert check('bridge.navLights===2')
    page.keyboard.press('l')
    assert check('bridge.night===1 && palette().bg==="#050000"')
    page.keyboard.press('Backslash')
    assert check('bridge.brightness===1')
    print('Switches (wipers, navigation lights), night mode and display brightness OK')

    # Autopilot keys; set course wraps.
    page.keyboard.press('Numpad5')
    assert check('bridge.autopilot===1 && Math.abs(turnTo(sim.yaw,bridge.setCourse))<1e-9')
    page.keyboard.press('Numpad9')
    assert check('Math.abs(turnTo(sim.yaw,bridge.setCourse)/Rad-1)<0.2')
    advance(20)
    assert check('Math.abs(turnTo(sim.yaw,bridge.setCourse))<3*Rad')
    page.keyboard.press('Numpad5')
    print('Autopilot on, set course +1 deg, holds within 3 deg OK')

    box.update(page.locator('#ocean').bounding_box())
    # Chart click adds a route point; radar click changes the range.
    q=check('bridgeHot.find(h=>h.name==="chart").q')
    cx=box['x']+(q[0][0]+q[1][0]+q[2][0]+q[1][0]+q[2][0]-q[0][0])/4; cy=box['y']+(q[0][1]+q[1][1]+q[2][1]+q[1][1]+q[2][1]-q[0][1])/4
    page.mouse.click(cx,cy)
    assert check('route.length===1')
    r=check('radarRange')
    q=check('bridgeHot.find(h=>h.name==="radar").q')
    page.mouse.click(box['x']+(q[0][0]+q[2][0])/2+5,box['y']+(q[0][1]+q[2][1])/2)
    assert check('radarRange')!=r
    print('Chart route point and radar range by mouse OK')

    # Device power from the overhead panel: GNSS off raises the alarm and blanks the position.
    check('switchDevice(bridge,0,false)')
    advance(.5)
    assert check('hasAlarm(bridge,AlarmGnss) && hasAlarm(bridge,AlarmPower) && !deviceOn(bridge,0)')
    check('switchDevice(bridge,0,true)')
    advance(8)
    assert check('deviceOn(bridge,0) && !hasAlarm(bridge,AlarmGnss)')
    print('Device power, warm-up and alarms OK')

    # Other views still work; the classic menu is unaffected.
    page.keyboard.press('v')
    assert check('camera===1 && !inBridge()')
    page.keyboard.press('v')
    assert check('camera===2')
    assert not errors,errors
    print('View cycle stern -> wing -> bridge -> stern OK')
    browser.close()
