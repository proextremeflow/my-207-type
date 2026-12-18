"""Import BuildLocal/Audio/S_*.wav into /Game/Baltic/Sound. UE PythonScript commandlet, after make_audio.py."""
from pathlib import Path
import unreal as u

ROOT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'BuildLocal/Audio'
LOOPS = {'S_Woda', 'S_Wiatr', 'S_Przyboj', 'S_Maszyny', 'S_Port', 'S_Muzyka', 'S_Smiglowiec'}
tools, assets = u.AssetToolsHelpers.get_asset_tools(), u.EditorAssetLibrary
for wav in sorted(ROOT.glob('S_*.wav')):
    task = u.AssetImportTask()
    task.filename, task.destination_path = str(wav), '/Game/Baltic/Sound'
    task.automated = task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])
    sound = assets.load_asset('/Game/Baltic/Sound/'+wav.stem)
    sound.set_editor_property('looping', wav.stem in LOOPS)
    sound.set_editor_property('sound_asset_compression_type', u.SoundAssetCompressionType.BINK_AUDIO)
    assert assets.save_loaded_asset(sound, False)
    u.log('BALTIC sound %s %.1f s' % (wav.stem, sound.get_editor_property('duration')))
