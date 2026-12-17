"""Optional end-to-end checks, with Playwright and its Chromium or CHROMIUM_PATH."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

url = (Path(__file__).resolve().parents[1]/'BuildLocal/Swina207.html').as_uri()
# Advance only animation timestamps. Do not write simulation variables.
clock = """
let fire = null;
window.requestAnimationFrame = f => {fire=f;return 1};
window.cancelAnimationFrame = () => {fire=null};
window.framesFor = n => {
    for(let i=0;i<n;i++) if(fire) {
        const f=fire;fire=null;f(last+250);
    }
};
"""
errors=[]
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM_PATH'),headless=True)
    page=browser.new_page(viewport={'width':1366,'height':768},has_touch=True)
    page.on('pageerror',lambda error: errors.append(str(error)))
    page.add_init_script(clock)
    page.goto(url)

    def advance(seconds):
        page.evaluate('n=>framesFor(n)',round(4*seconds))

    def tap(selector):
        page.locator(selector).tap(timeout=15000)

    press=page.keyboard.press
    check=page.evaluate
    for w,h in [(1366,768),(390,844),(360,640),(844,390),(768,1024),(320,620)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert check('document.body.scrollWidth')<=w
        press('Enter')
        assert check('active && !demo')
        assert check('document.body.scrollWidth')<=w
        assert check('document.body.scrollHeight')<=h
        press('m')
    page.set_viewport_size(dict(width=390,height=844))
    tap('#conditions')
    tap('#play')
    assert check('sim.wind===4')
    tap('[data-key="KeyW"]')
    assert abs(check('sim.portCmd')-.2)<1e-8
    tap('[data-key="KeyX"]')
    assert check('sim.portCmd')==0
    tap('#hold')
    advance(2)
    assert check('sim.time')==0
    tap('#continue')
    advance(1)
    assert abs(check('sim.time')-1)<1e-7
    tap('#back')
    tap('#conditions')
    tap('#play')
    assert check('sim.wind===0 && sim.time===0')
    print('Layout, touch, conditions, neutral, pause, resume, menu OK')
    advance(8)
    page.keyboard.down('ArrowLeft')
    advance(6)
    page.keyboard.up('ArrowLeft')
    advance(6)
    for _ in range(3):
        tap('[data-key="KeyS"]')
    advance(6)
    tap('[data-key="KeyX"]')
    assert check('gate(sim)===0 && !el("rope").disabled')
    tap('#rope')
    advance(24)
    assert check('sim.phase===Berth')
    print('Manual win',check('[sim.time,sim.score]'))
    tap('#again')
    for _ in range(5):
        press('w')
    advance(30)
    assert check('sim.phase===Impact')
    print('Hard contact ends the round')
    tap('#menu')
    tap('#show')
    assert check('demo && !!draw3d && camera===1'), 'Chromium needs WebGL for this test'
    for _ in range(3):
        advance(.25)
        assert check('el("ocean").getContext("webgl").getError()===0')
        press('v')
    assert check('camera===0')
    advance(50)
    assert check('sim.phase===Berth && Math.abs(sim.score-87.7131064)<1e-6')
    print('Demo win',check('[sim.time,sim.score]'))
    press('m')
    page.set_viewport_size(dict(width=390,height=844))
    tap('#sail')
    assert check('sim.voyage===1 && camera===1 && !gun')
    page.keyboard.down('d')
    advance(.5)
    assert check('sim.rudder>0 && sim.helm===1')
    page.keyboard.up('d')
    page.keyboard.down('a')
    advance(1)
    page.keyboard.up('a')
    assert check('sim.rudder<0 && sim.helm===0')
    press('z')
    press('e')
    assert check('Math.abs(sim.portCmd-.4)<.001 && Math.abs(sim.stbdCmd-.8)<.001')
    press('v')
    assert check('camera===2')
    tap('#scope')
    assert check('zoom===2')
    tap('#ukf')
    tap('#call')
    assert check('radio===1 && until>sim.time')
    tap('#mapKey')
    assert check('overview && !el("credit").hidden')
    press('b')
    press('h')
    press('h')
    assert check('radius===2000 && factor===20')
    advance(.25)
    assert check('sim.time>=6.49 && sim.phase===Sailing')
    tap('#mapKey')
    tap('#hold')
    tap('#continue')
    tap('#back')
    print('Voyage, WASD, independent shafts, bridge, binoculars, UKF, chart and time scale OK')
    tap('#range')
    assert check('gun && sim.voyage===4 && factor===1 && camera===1')
    tap('#trigger')
    assert check('sim.shots===1 && hitCount(sim)===1')
    page.keyboard.down('j')
    advance(.75)
    page.keyboard.up('j')
    press('Space')
    assert check('hitCount(sim)===2')
    page.keyboard.down('l')
    advance(1.5)
    page.keyboard.up('l')
    page.mouse.click(180,240)
    assert check('hitCount(sim)===3 && sim.shots===3')
    press('g')
    assert check('!gun && !overview && !held.size')
    press('r')
    assert check('gun && sim.voyage===4 && !sim.shots')
    for w,h in [(360,640),(844,390),(320,620),(412,915),(1366,768)]:
        page.set_viewport_size(dict(width=w,height=h))
        assert check('document.body.scrollWidth')<=w
        assert check('document.body.scrollHeight')<=h
        assert check('el("ocean").getContext("webgl").getError()===0')
    print('Three targets using touch, keyboard and mouse, reset and layouts OK')
    press('m')
    press('5')
    press('Tab')
    press('h')
    press('h')
    advance(8)
    assert check('sim.phase===Aground && !el("overlay").hidden')
    press('r')
    assert check('sim.voyage===5 && sim.phase===Sailing')
    print('Land collision and retry OK')
    page.close()
    page=browser.new_page(viewport={'width':360,'height':640})
    page.on('pageerror',lambda error: errors.append(str(error)))
    page.add_init_script("""
        const original=HTMLCanvasElement.prototype.getContext;
        HTMLCanvasElement.prototype.getContext=function(k,...args){
            if(k==='webgl')return null;
            return original.call(this,k,...args)
        };
    """)
    page.goto(url)
    page.keyboard.press('t')
    assert page.evaluate('active && camera===0 && el("view").hidden')
    page.keyboard.press('m')
    page.keyboard.press('3')
    assert page.evaluate('sim.voyage===3 && camera===0 && !el("glass").hidden')
    print('No WebGL fallback OK')
    assert not errors,errors
    browser.close()
