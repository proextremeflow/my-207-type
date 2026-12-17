"""Coastal UI regression. Playwright + Chromium. No changes to the ship or world from the test."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

build = Path(__file__).resolve().parents[1]/'BuildLocal'
errors = []
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv('CHROMIUM_PATH'), headless=True)
    page = browser.new_page(viewport={'width': 1152, 'height': 720})
    page.on('pageerror', lambda e: errors.append(str(e)))
    page.on('console', lambda m: print(m.text[:400]) if m.type == "error" else None)
    page.add_init_script("""
        let nextFrame;
        window.requestAnimationFrame = f => {nextFrame=f;return 1};
        window.cancelAnimationFrame = ()=>{nextFrame=null};
        window.framesFor = n=>{while(n-- && nextFrame){const f=nextFrame;nextFrame=null;f(last+100)}};
    """)
    page.goto((build/'Swina207.html').as_uri())
    check,click,press=page.evaluate,page.click,page.keyboard.press
    frame=lambda n=1:check('n=>framesFor(n)', n)
    assert not errors,errors
    frame()
    assert check('!!draw3d && !!window.lastCam')
    page.screenshot(path=str(build/'title.png'))
    click('#tAbout')
    assert check('el("aboutPanel").textContent.includes(credits.disclaimer) && el("aboutPanel").textContent.includes(credits.version)')
    click('#aBack'); click('#tPostcard'); click('#bGo'); frame()
    assert check('sim.coastalMode===1 && !sim.portCmd && !sim.stbdCmd && !sim.targets && !play.zone && !play.shoal && el("camp").hidden')
    click('#mapKey'); frame()
    assert check('overview && !gun')
    click('#mapKey'); frame()
    assert check('!overview')
    press('g');press('n')
    assert check('!gun && !sim.gear')
    click('#skyKey')
    for index in [0,2,3,1]:
        page.select_option('#season',str(index));frame()
        assert check('seasonOf(sim)')==index
    page.fill('#skyClock','1170');click('#skyClose');frame()
    assert check('sim.clock===1170')
    page.screenshot(path=str(build/'voyage.png'))
    click('#photoKey')
    before=check('[sim.time,sim.clock,sim.x,sim.y,world.bx[0]]')
    old=check('photo.eye.slice()')
    page.keyboard.down('w');frame(3);page.keyboard.up('w')
    page.fill('#fov','33');page.fill('#ev','0.5');frame()
    assert check('photo.fov===33 && photo.ev===.5 && clean && !el("lens").hidden')
    assert old!=check('photo.eye')
    assert before==check('[sim.time,sim.clock,sim.x,sim.y,world.bx[0]]')
    with page.expect_download() as result:
        click('#takePhoto')
    image=build/'postcard.png'
    result.value.save_as(image)
    assert image.read_bytes().startswith(b'\x89PNG') and image.stat().st_size>10000
    press('Escape');frame()
    assert check('!photo && !clean && !paused && sim.time>'+str(before[0]))
    press('Escape');click('#uSave');click('[data-save="1"]'); click('#lBack'); click('#uMenu')
    click('#tLoad');click('[data-load="1"]');frame()
    assert check('sim.coastalMode===1 && sim.clock===1170')
    press('m');click('#tNight');click('#bGo');frame()
    assert check('sim.coastalMode===2 && isNight(sim) && el("goal").textContent.includes("1/4")')
    click('#mapKey');frame()
    assert check('overview && el("hint").textContent.includes("nocnego rejsu")')
    click('#mapKey');frame()
    press('l');frame()
    assert check('el("step").textContent.includes("Welcome")')
    page.screenshot(path=str(build/'night.png'))
    press('r');frame()
    assert check('sim.coastalMode===2 && sim.step===0 && sim.time<1')
    press('m')
    page.set_viewport_size(dict(width=360,height=640))
    assert check('document.body.scrollWidth<=360')
    click('#tPostcard');click('#bGo');frame();click('#photoKey');frame()
    assert check('photo && el("lens").getBoundingClientRect().right<=360')
    click('#closePhoto')
    assert not errors,errors
    print('OK  branding, four seasons, postcard, free camera, freeze, PNG, resume, save/load, night, VTS, restart and mobile')
    browser.close()
