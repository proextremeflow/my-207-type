"""Release checks for the browser build of Trałowiec: Świnoujście 1.0 (title, menus, profiles,
saves with checksums, campaign HUD, scoring, double-award protection, settings).
Runs the real shell (no TEST_MODE). Test setup lines that write game state say so."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

url=(Path(__file__).resolve().parents[1]/'BuildLocal/Swina207.html').as_uri()
clock="""
let fire=null;
window.requestAnimationFrame=f=>{fire=f;return 1};
window.cancelAnimationFrame=()=>{fire=null};
window.framesFor=n=>{for(let i=0;i<n;i++)if(fire){const f=fire;fire=null;f(last+250);}};
"""
errors=[]
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('CHROMIUM_PATH'),headless=True)
    page=browser.new_page(viewport={'width':1366,'height':768})
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.add_init_script(clock)
    page.goto(url)
    check=page.evaluate
    advance=lambda s: check('n=>framesFor(n)',round(4*s))

    # Title, first profile, campaign locks.
    assert check('!el("title").hidden && attract && players.list.length===1 && profile().name==="Kapitan"')
    for b in ['tNew','tCont','tLoad','tMissions','tFree','tProfile','tSettings','tControls','tAbout','tQuit']:
        assert check(f'!!el("{b}")'),b
    assert check('el("tCont").disabled')
    page.click('#tMissions')
    assert check('!document.querySelector("[data-c=\\"1\\"]").disabled && document.querySelector("[data-c=\\"2\\"]").disabled && !document.querySelector("[data-c=\\"10\\"]").disabled')
    page.click('[data-c="1"]')
    assert check('el("briefPanel").textContent.includes("Pierwszy rejs") && el("briefPanel").textContent.includes("Sukces")')
    page.click('#bGo')
    assert check('active && !attract && launch.campaign===1 && el("title").hidden && !el("camp").hidden')
    advance(30)
    assert check('el("camp").textContent.includes("MISJA 01")')
    print('Title, first profile, mission locks, briefing and campaign start OK')

    # Pause, save twice, corrupt the main record, load from the backup.
    page.keyboard.press('Escape')
    assert check('paused && !el("pausePanel").hidden')
    t1=check('sim.time')
    page.click('#uSave'); page.click('[data-save="1"]')
    page.click('#lBack'); page.click('#uResume'); advance(10)
    page.keyboard.press('Escape'); page.click('#uSave'); page.click('[data-save="1"]')
    t2=check('readSafe("save."+players.current+".1").sim.time')
    assert t2>t1
    check('localStorage.setItem("tsw.save."+players.current+".1",JSON.stringify({sum:"0",body:"{broken"}))')  # test setup: corruption
    loaded=check('readSafe("save."+players.current+".1")')
    assert loaded and abs(loaded['sim']['time']-t1)<1e-9,(loaded and loaded['sim']['time'],t1)
    page.click('[data-load="1"]')
    assert check('active && !paused && Math.abs(sim.time-%r)<1e-9' % t1)
    print('Pause menu, manual save, checksum fallback to backup and load OK')

    # Mission end: score, profile, achievement, unlock; the same run cannot be awarded twice.
    page.keyboard.press('Escape'); page.click('#uSave'); page.click('[data-save="2"]'); page.click('#lBack'); page.click('#uResume')
    check('sim.phase=Complete')  # test setup: finish the mission
    advance(1)
    assert check('!el("resultPanel").hidden && el("resultPanel").textContent.includes("Misja wykonana")')
    p=check('profile()')
    assert p['missions']['1']['done'] and p['missions']['1']['plays']==1 and p['score']>0 and 'first-voyage' in p['achievements'],p
    page.click('#rMenu')
    page.click('#tMissions')
    assert check('!document.querySelector("[data-c=\\"2\\"]").disabled')
    page.click('#selBack'); page.click('#tLoad'); page.click('[data-load="2"]')
    check('sim.phase=Complete')  # test setup: finish the same run again from its save
    advance(1)
    p2=check('profile()')
    assert p2['missions']['1']['plays']==1 and p2['score']==p['score'],p2
    page.click('#rMenu')
    print('Score, profile, achievement, unlock and double-award protection OK')

    # MAYDAY radio dialog in the HUD.
    check('profile();const p=profile();p.missions[6]={done:true,best:1,stars:1,plays:1};saveProfile(p)')  # test setup: unlock 7
    page.click('#tMissions'); page.click('[data-c="7"]'); page.click('#bGo')
    page.keyboard.press('h'); page.keyboard.press('h')
    for _ in range(30):
        advance(1)
        if check('play.stage===1'): break
    assert check('play.stage===1 && el("camp").querySelectorAll("[data-call]").length===3')
    page.click('[data-call="3"]')
    assert check('play.wrongCalls===1 && play.stage===1')
    page.click('[data-call="1"]')
    assert check('play.stage===2')
    print('MAYDAY event and radio choice in the HUD OK')

    # Map edge warning and countdown, smoke generator and its puffs.
    check('sim.x=coast.north-790;sim.y=2000;sim.yaw=0')  # test setup: next to the northern edge
    page.keyboard.press('h')
    advance(2)
    assert check('play.zone>0 && el("alert").textContent.includes("OPUSZCZASZ REJON DZIAŁAŃ") && el("alert").textContent.includes("ZAWRÓĆ")')
    page.keyboard.press('4'); advance(6)
    assert check('play.smokeOn===1 && [...play.pa].filter(a=>a>=0).length>=3')
    print('Map edge warning with countdown and smoke generator OK')

    # Settings: volumes persist, presets, profile switch keeps data apart.
    page.keyboard.press('Escape'); page.click('#uSettings')
    page.locator('[data-vol="music"]').fill('0.2')
    page.select_option('#sPreset','ultra')
    assert check('JSON.parse(localStorage.getItem("tsw.audio")).music===0.2 && settings.quality==="ultra" && quality().smoke===128')
    page.click('#sBack'); page.click('#uMenu')
    page.click('#tProfile'); page.fill('#pName','Gość'); page.click('#pNew')
    assert check('profile().name==="Gość" && profile().score===0 && players.list.length===2')
    page.click('#pBack')
    print('Settings, presets and separate profiles OK')
    assert not errors,errors
    browser.close()
