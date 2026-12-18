"""Generate one offline file. No network, bundler or duplicated JS physics model."""
from pathlib import Path
import base64, re, json, configparser
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'BuildLocal'
OUT.mkdir(exist_ok=True)
def source_as_js():
    source=(ROOT/'Source/Tralowiec207/HarborSim.h').read_text(encoding='utf-8')
    source=source.split('// BEGIN MODEL')[1].split('// END MODEL')[0]
    # 0.5: the systemic world (birds, civilian traffic) lives in WorldSim.h with the same subset,
    # plus fixed-size double arrays in struct World and constexpr double tables.
    world=(ROOT/'Source/Tralowiec207/WorldSim.h').read_text(encoding='utf-8')
    source+=world.split('// BEGIN WORLD')[1].split('// END WORLD')[0]
    game=(ROOT/'Source/Tralowiec207/GameSim.h').read_text(encoding='utf-8')
    source+=game.split('// BEGIN GAME')[1].split('// END GAME')[0]
    bridge=(ROOT/'Source/Tralowiec207/BridgeSim.h').read_text(encoding='utf-8')
    source+=bridge.split('// BEGIN BRIDGE')[1].split('// END BRIDGE')[0]
    # Playable release: the generic Singularity core and its ship adapter (ShipMind.h).
    core=(ROOT/'Source/Tralowiec207/SingularityCore.h').read_text(encoding='utf-8')
    source+=core.split('// BEGIN SINGULARITY')[1].split('// END SINGULARITY')[0]
    mind=(ROOT/'Source/Tralowiec207/ShipMind.h').read_text(encoding='utf-8')
    source+=mind.split('// BEGIN SHIPMIND')[1].split('// END SHIPMIND')[0]
    walk=(ROOT/'Source/Tralowiec207/ShipWalk.h').read_text(encoding='utf-8')
    source+=walk.split('// BEGIN WALK')[1].split('// END WALK')[0]
    source=re.sub(r'constexpr double (\w+)\[\] *= *\{([^}]*)\};',r'const \1 = [\2];',source)
    source=source.replace('static_cast<int>(','Math.trunc(')
    source=re.sub(r'constexpr (double|int) ', 'const ',source)
    def fields(body):
        body=re.sub(r'double (\w+)\[(\w+)\] = \{\};',r'\1:new Float64Array(\2),',body)
        return re.sub(r'(?:double|int) (\w+) = ([^;]+);',r'\1:\2,',body)
    source=re.sub(r'struct (State|World|Play|Bridge|Singularity|Life|Walk)\s*\{(.*?)\n\};',
                  lambda m: 'function new'+m[1]+'() {return {'+fields(m[2])+'};}',source,flags=re.S)
    source=re.sub(r'inline \w+ (\w+)\(([^)]*)\)',
                  lambda m: 'function '+m[1]+'('+re.sub(r'(?:const State&|State&|const World&|World&|const Play&|Play&|const Bridge&|Bridge&|const Singularity&|Singularity&|const Life&|Life&|const Walk&|Walk&|const Coast&|double|bool|int) ','',m[2])+')',source)
    source=re.sub(r'const (double|int|bool) ', 'const ',source)
    source=re.sub(r'\b(double|int|bool) ', 'let ',source)
    source=source.replace('std::','Math.').replace('const Shore& ', 'const ')
    assert 'State&' not in source and 'World&' not in source and 'Play&' not in source and 'Bridge&' not in source and 'Singularity&' not in source and 'Life&' not in source and 'Walk&' not in source and 'constexpr' not in source
    return source

def build():
    credits=configparser.ConfigParser(interpolation=None,strict=False)
    credits.read(ROOT/'Config/DefaultGame.ini',encoding='utf-8-sig')
    meta=dict(credits['MY207.Credits'])
    meta['version']=credits['/Script/EngineSettings.GeneralProjectSettings']['ProjectVersion']
    core=source_as_js()
    (OUT/'model.js').write_text(core,encoding='utf-8')
    template=(ROOT/'Preview/index.html').read_text(encoding='utf-8')
    for key,src in [('MODEL',core),('META',json.dumps(meta).replace('<',r'\u003c')),
                    ('PHOTO_MODE',(ROOT/'Preview/photo.js').read_text(encoding='utf-8')),('SCENE',(ROOT/'Preview/scene.js').read_text(encoding='utf-8')),
                    ('REGION',(ROOT/'Preview/region.js').read_text(encoding='utf-8')),
                    ('VOYAGE',(ROOT/'Preview/voyage.js').read_text(encoding='utf-8')),
                    ('NAVDATA',base64.b64encode((ROOT/'Content/Data/Swina.nav').read_bytes()).decode()),
                    ('TERRAIN',base64.b64encode((ROOT/'Content/Data/Swina.map3').read_bytes()).decode()),
                    ('GAME',(ROOT/'Preview/game.js').read_text(encoding='utf-8')),
                    ('BRIDGE',(ROOT/'Preview/bridge.js').read_text(encoding='utf-8')),
                    ('INTERIOR',(ROOT/'Preview/interior.js').read_text(encoding='utf-8')),
                    ('SHELL',(ROOT/'Preview/shell.js').read_text(encoding='utf-8')),
                    ('MESH',base64.b64encode((ROOT/'Content/Data/Gardno.ship').read_bytes()).decode()),
                    ('PHOTO',base64.b64encode((ROOT/'Docs/Gardno.jpg').read_bytes()).decode())]:
        assert '@@'+key+'@@' in template
        template=template.replace('@@'+key+'@@',src)
    (OUT/'Swina207.html').write_text(template,encoding='utf-8')
    print('BuildLocal/Swina207.html')
if __name__=='__main__': build()
