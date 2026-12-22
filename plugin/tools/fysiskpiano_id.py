"""Single source of truth for the FysiskPiano plugin identity (read by all tools)."""
VERSION = '0.1.0'
VERSIONS = {'0.1.0', '0.1.0.0'}
_maj, _min, _pat = (int(x) for x in VERSION.split('.'))
AU_VERSION = (_maj << 16) + (_min << 8) + _pat        # same formula as JUCE (0.1.0 -> 0x100)
BUNDLE_ID = 'no.artinod.fysiskpiano'
# aumu = music device (instrument): MIDI in, stereo out.
AU_TYPE, AU_SUBTYPE, AU_MANUFACTURER = 'aumu', 'FyPn', 'Artn'
ARTEFACT_DIR = 'FysiskPiano_artefacts'
PACKAGE_ROOT = f'FysiskPiano-{VERSION}-BUILT/'
BASE_NAME = 'FYSISK PIANO'
