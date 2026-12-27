// Patches and parameters over USB MIDI SysEx, for the patch editor: https://electrotechnique.cc/editor/?synth=momentum
//
//   F0 7D 45 54 01 <command> <data...> F7
//
// All data is 7 bit. A parameter value is two bytes: value >> 7, value & 127. A string is its length,
// then ASCII (0x20-0x7E). Banks and slots count from 0. A patch is its name, the number of parameters,
// then the value of each in ID order. If the editor and the firmware know a different number of
// parameters, the ones both know are used and the rest are left alone.
//
//   To the synth                            From the synth
//   01 Hello                                41 protocol version, number of parameters, bank, slot,
//                                              SD card present, firmware version string
//   02 Request the current patch            42 bank, slot, patch (with edits that aren't saved)
//   03 Set a parameter: ID, value           43 ID, value: changed on the panel
//   04 Load a patch, without saving it
//   05 Save: bank, slot, name               45 bank, slot: another patch was recalled, saved or
//                                              initialised on the synth
//   06 Request patch names: bank            46 bank, slot, number of patches in the bank
//                                              (0 for 128), name
//                                           7F command, SysexStatus: the result of 03 (only if it
//                                              failed), 04, 05, and 06 (after the last name)
//
// 43 and 45 are only sent once an editor has said Hello. A slot equal to the number of patches in the
// bank saves a new patch.
//
// Everything here runs in the main loop: the handler from usbMIDI.read(), sysexService() from loop().
// SysEx must never be sent from the display thread or an interrupt.
//
// Included once, from main.cpp.

#ifndef MOMENTUM_SYSEX_H
#define MOMENTUM_SYSEX_H

// 7D is the manufacturer ID for non-commercial use, then "ET", then 01 for Momentum
const uint8_t SYSEX_HEADER[] = {0xF0, 0x7D, 0x45, 0x54, 0x01};
#define SYSEX_PROTOCOL 1

enum SysexCommand : uint8_t
{
    SYSEX_HELLO = 0x01,
    SYSEX_GET_PATCH = 0x02,
    SYSEX_SET_PARAMETER = 0x03,
    SYSEX_LOAD_PATCH = 0x04,
    SYSEX_SAVE = 0x05,
    SYSEX_GET_NAMES = 0x06,
    SYSEX_HELLO_REPLY = 0x41,
    SYSEX_PATCH = 0x42,
    SYSEX_PARAMETER_CHANGED = 0x43,
    SYSEX_PATCH_CHANGED = 0x45,
    SYSEX_NAME = 0x46,
    SYSEX_RESULT = 0x7F
};

enum SysexStatus : uint8_t
{
    SYSEX_OK = 0,
    SYSEX_BAD_MESSAGE = 1,
    SYSEX_OUT_OF_RANGE = 2, // Parameter ID or value
    SYSEX_NO_CARD = 3,
    SYSEX_BAD_SLOT = 4,  // Bank or slot
    SYSEX_BANK_FULL = 5, // Kept for the editor: slot 128 doesn't fit in 7 bits, so it can't be asked for
    SYSEX_BUSY = 6,      // On a page that saves, renames, deletes or updates the firmware
    SYSEX_WRITE_FAILED = 7
};

struct SysexParameter
{
    uint8_t PatchStruct::*field;
    uint8_t max;
    uint8_t control; // For myControlChange()
};

// A parameter's ID is its position here. IDs are in use by editors: only ever add to the end
const SysexParameter SYSEX_PARAMETERS[] PROGMEM = {
    {&PatchStruct::OscLevelA, 127, CCoscLevelA}, // 0
    {&PatchStruct::OscLevelB, 127, CCoscLevelB},
    {&PatchStruct::NoiseLevel, 127, CCnoiseLevel},
    {&PatchStruct::Unison, 2, CCunison},
    {&PatchStruct::OscFX, 2, CCoscfx},
    {&PatchStruct::Detune, 127, CCdetune},
    {&PatchStruct::KeyTracking, 127, CCkeytracking},
    {&PatchStruct::Glide, 127, CCglide},
    {&PatchStruct::PitchA, 127, CCpitchA},
    {&PatchStruct::PitchB, 127, CCpitchB},
    {&PatchStruct::WaveformA, 127, CCoscwaveformA}, // 10
    {&PatchStruct::WaveformB, 127, CCoscwaveformB},
    {&PatchStruct::HarmonicWaveA, 63, CCharmonicwaveA},
    {&PatchStruct::HarmonicWaveB, 63, CCharmonicwaveB},
    {&PatchStruct::PWMSourceA, 2, CCpwmSourceA},
    {&PatchStruct::PWMSourceB, 2, CCpwmSourceB},
    {&PatchStruct::PWMA_Amount, 127, CCpwmAmtA},
    {&PatchStruct::PWMB_Amount, 127, CCpwmAmtB},
    {&PatchStruct::PWMRateA, 127, CCpwmRateA},
    {&PatchStruct::PWMRateB, 127, CCpwmRateB},
    {&PatchStruct::PWA_Amount, 127, CCpwA}, // 20
    {&PatchStruct::PWB_Amount, 127, CCpwB},
    {&PatchStruct::FilterRes, 127, CCfilterres},
    {&PatchStruct::FilterFreq, 255, filterfreq256},
    {&PatchStruct::FilterMixer, 127, CCfiltermixer},
    {&PatchStruct::FilterEnv, 127, CCfilterenv},
    {&PatchStruct::PitchLFOAmt, 127, CCosclfoamt},
    {&PatchStruct::PitchLFORate, 127, CCoscLfoRate},
    {&PatchStruct::PitchLFOWaveform, 127, CCoscLfoWaveform},
    {&PatchStruct::PitchLFORetrig, 1, CCosclforetrig},
    {&PatchStruct::PitchLFOMidiClkSync, 1, CCoscLFOMidiClkSync}, // 30
    {&PatchStruct::FilterLFORate, 127, CCfilterlforate},
    {&PatchStruct::FilterLFORetrig, 1, CCfilterlforetrig},
    {&PatchStruct::FilterLFOMidiClkSync, 1, CCfilterLFOMidiClkSync},
    {&PatchStruct::FilterLfoAmt, 127, CCfilterlfoamt},
    {&PatchStruct::FilterLFOWaveform, 127, CCfilterlfowaveform},
    {&PatchStruct::FilterAttack, 127, CCfilterattack},
    {&PatchStruct::FilterDecay, 127, CCfilterdecay},
    {&PatchStruct::FilterSustain, 127, CCfiltersustain},
    {&PatchStruct::FilterRelease, 127, CCfilterrelease},
    {&PatchStruct::Attack, 127, CCampattack}, // 40
    {&PatchStruct::Decay, 127, CCampdecay},
    {&PatchStruct::Sustain, 127, CCampsustain},
    {&PatchStruct::Release, 127, CCamprelease},
    {&PatchStruct::EnsembleEffectAmt, 127, CCensemblefxamt},
    {&PatchStruct::EnsembleEffectMix, 127, CCensemblefxmix},
    {&PatchStruct::ReverbEffectTime, 127, CCreverbfxtime},
    {&PatchStruct::ReverbEffectMix, 127, CCreverbfxmix},
    {&PatchStruct::EnsembleEffectDepth, 127, CCensemblefxdepth},
    {&PatchStruct::EnsembleEffectDelay, 127, CCensemblefxdelay},
    {&PatchStruct::ReverbEffectDamping, 127, CCreverbfxdamping}, // 50
    {&PatchStruct::ReverbEffectBassCut, 127, CCreverbfxbasscut},
    {&PatchStruct::DelayEffectTime, 127, CCdelayfxtime},
    {&PatchStruct::DelayEffectFeedback, 127, CCdelayfxfeedback},
    {&PatchStruct::DelayEffectMix, 127, CCdelayfxmix},
    {&PatchStruct::DelayEffectTone, 127, CCdelayfxtone},
    {&PatchStruct::DelayEffectSync, 1, CCdelayfxsync},
    {&PatchStruct::DelayEffectLowCut, 127, CCdelayfxlowcut},
    {&PatchStruct::DelayEffectMod, 127, CCdelayfxmod},
    {&PatchStruct::DelayEffectWidth, 127, CCdelayfxwidth},
    {&PatchStruct::ReverbEffectPreDelay, 127, CCreverbfxpredelay}, // 60
    {&PatchStruct::ReverbEffectTone, 127, CCreverbfxtone},
    {&PatchStruct::ReverbEffectMod, 127, CCreverbfxmod},
    {&PatchStruct::ReverbEffectDiffusion, 127, CCreverbfxdiffusion},
    {&PatchStruct::PitchEnv, 127, CCpitchenv},
    {&PatchStruct::VelocitySensitivity, 4, CCvelocitySens},
    {&PatchStruct::FilterVelocitySensitivity, 4, CCFilterVelocitySens},
    {&PatchStruct::ChordDetune, 127, CCdetune},
    {&PatchStruct::MonophonicMode, 4, CCmonomode},
    {&PatchStruct::FilterEnvShape, 17, filterenvshape},
    {&PatchStruct::AmpEnvShape, 17, ampenvshape}, // 70
    {&PatchStruct::GlideShape, 1, glideshape},
    {&PatchStruct::PitchBend, 12, pitchbendrange},
    {&PatchStruct::PitchModWheelDepth, 10, pitchmodwheeldepth},
    {&PatchStruct::FilterModWheelDepth, 10, filtermodwheeldepth}, // 74
};
const uint8_t SYSEX_COUNT = sizeof(SYSEX_PARAMETERS) / sizeof(SYSEX_PARAMETERS[0]);
static_assert(sizeof(SYSEX_PARAMETERS) / sizeof(SYSEX_PARAMETERS[0]) < 128, "Parameter IDs are 7 bit");

extern boolean patchRecallPending;
extern volatile boolean midiDiscard;
FLASHMEM void updatePatchnameAndIndex(String name, uint32_t index, uint32_t UID);

boolean sysexActive = false;       // An editor has said Hello
boolean sysexPatchChanged = false; // Set by setCurrentPatchData()
// Where the current patch came from. currentBankIndex and currentPatchIndex also move while browsing
uint8_t sysexBank = 0;
uint8_t sysexSlot = 0;

// Patch names being sent, one each time sysexService() is called, so notes aren't held up by the SD card
enum SysexNames : uint8_t
{
    SYSEX_NAMES_NONE,
    SYSEX_NAMES_CHECK, // Drop those with no file, for the number of patches
    SYSEX_NAMES_SEND
};
SysexNames sysexNames = SYSEX_NAMES_NONE;
uint8_t sysexNamesBank = 0;
uint8_t sysexNamesPos = 0;
uint8_t sysexNamesCount = 0;
uint8_t sysexNamesFound = 0;
DMAMEM uint32_t sysexNamesUID[PATCHES_LIMIT];

// Builds and sends a message
class SysexMessage
{
public:
    explicit SysexMessage(SysexCommand command)
    {
        memcpy(data, SYSEX_HEADER, sizeof(SYSEX_HEADER));
        length = sizeof(SYSEX_HEADER);
        add(command);
    }
    void add(uint8_t b)
    {
        if (length < sizeof(data) - 1)
            data[length++] = b & 0x7F;
    }
    void addValue(uint8_t value)
    {
        add(value >> 7);
        add(value);
    }
    void addString(const char *s)
    {
        const uint8_t n = strnlen(s, sizeof(PatchStruct::PatchName) - 1);
        add(n);
        for (uint8_t i = 0; i < n; i++)
            add(s[i] >= 0x20 && s[i] <= 0x7E ? s[i] : ' ');
    }
    void send()
    {
        data[length++] = 0xF7;
        usbMIDI.sendSysEx(length, data, true);
    }

private:
    uint8_t data[sizeof(SYSEX_HEADER) + 8 + sizeof(PatchStruct::PatchName) + 2 * SYSEX_COUNT];
    uint16_t length;
};

FLASHMEM void sysexResult(uint8_t command, SysexStatus status)
{
    SysexMessage m(SYSEX_RESULT);
    m.add(command);
    m.add(status);
    m.send();
}

// CC 107 can put a value out of range into a patch, and a CC of an Off/On parameter is On for 1-127
FLASHMEM uint8_t sysexValue(uint8_t id)
{
    return min(currentPatch.*SYSEX_PARAMETERS[id].field, SYSEX_PARAMETERS[id].max);
}

// Another patch since this was last called?
FLASHMEM boolean sysexCheckPatchChanged()
{
    if (!sysexPatchChanged)
        return false;
    sysexPatchChanged = false;
    sysexBank = currentBankIndex;
    sysexSlot = currentPatchIndex;
    return true;
}

// Called when a control on the panel has changed a parameter
FLASHMEM void sysexPanelChange(uint8_t control)
{
    if (!sysexActive)
        return;
    for (uint8_t id = 0; id < SYSEX_COUNT; id++)
    {
        const SysexParameter &p = SYSEX_PARAMETERS[id];
        if (p.control != control)
            continue;
        // One control for two parameters: the chord in Chord unison mode, otherwise the detune
        if (control == CCdetune && (p.field == &PatchStruct::ChordDetune) != (groupvec[activeGroupIndex]->params().unisonMode == 2))
            continue;
        SysexMessage m(SYSEX_PARAMETER_CHANGED);
        m.add(id);
        m.addValue(sysexValue(id));
        m.send();
        return;
    }
}

FLASHMEM void sysexSendHello()
{
    sysexCheckPatchChanged();
    SysexMessage m(SYSEX_HELLO_REPLY);
    m.add(SYSEX_PROTOCOL);
    m.add(SYSEX_COUNT);
    m.add(sysexBank);
    m.add(sysexSlot);
    m.add(cardStatus ? 1 : 0);
    m.addString(VERSION);
    m.send();
}

FLASHMEM void sysexSendPatch()
{
    sysexCheckPatchChanged();
    SysexMessage m(SYSEX_PATCH);
    m.add(sysexBank);
    m.add(sysexSlot);
    m.addString(currentPatch.PatchName);
    m.add(SYSEX_COUNT);
    for (uint8_t id = 0; id < SYSEX_COUNT; id++)
        m.addValue(sysexValue(id));
    m.send();
}

FLASHMEM void sysexSetParameter(uint8_t id, uint8_t value)
{
    LockGuard lock(displayLock); // The display renders from the state changed here
    const SysexParameter &p = SYSEX_PARAMETERS[id];
    if (p.control == CCdetune)
    {
        // The control changes the one the unison mode uses. The other is set as setCurrentPatchData() does
        VoiceParams &params = groupvec[activeGroupIndex]->params();
        const boolean chord = p.field == &PatchStruct::ChordDetune;
        if (chord != (params.unisonMode == 2))
        {
            currentPatch.*p.field = value;
            if (chord)
                params.chordDetune = value;
            else
                params.detune = 1.0f - (MAXDETUNE * POWER[value]);
            return;
        }
    }
    myControlChange(midiChannel, p.control, value);
}

FLASHMEM void sysexLoadPatch(const char *name, const uint8_t *values, uint8_t count)
{
    LockGuard lock(displayLock);
    patchRecallPending = false; // It would replace this patch
    silence();
    strlcpy(currentPatch.PatchName, name, sizeof(currentPatch.PatchName));
    currentPatch.UID = 0; // Not a patch on the SD card
    for (uint8_t id = 0; id < count && id < SYSEX_COUNT; id++)
        currentPatch.*SYSEX_PARAMETERS[id].field = values[id * 2] << 7 | values[id * 2 + 1];
    // The editor has these values, so don't send them back as CCs or say that the patch changed
    const boolean wasSendCC = sendCC, wasChanged = sysexPatchChanged;
    sendCC = false;
    setCurrentPatchData();
    sendCC = wasSendCC;
    sysexPatchChanged = wasChanged;
}

// Pages where the patch list, a name or a file is in use
FLASHMEM boolean sysexBusy()
{
    switch (state)
    {
    case State::SAVE:
    case State::PATCHSAVING:
    case State::DELETEPATCH:
    case State::DELETEMSG:
    case State::RENAMEPATCH:
    case State::CHOOSECHARPATCH:
    case State::DELETECHARPATCH:
    case State::EDITBANK:
    case State::RENAMEBANK:
    case State::CHOOSECHARBANK:
    case State::DELETECHARBANK:
    case State::DELETEBANKMSG:
    case State::RENAMESEQUENCE:
    case State::CHOOSECHARSEQUENCE:
    case State::DELETECHARSEQUENCE:
    case State::RENAMEPERFORMANCE:
    case State::CHOOSECHARPERFORMANCE:
    case State::DELETECHARPERFORMANCE:
    case State::PERFORMANCEPATCHEDIT:
    case State::PERFORMANCEENCEDIT:
    case State::PERFORMANCEMIDIEDIT:
    case State::FIRMWAREUPDATE:
    case State::FIRMWAREDELETE:
    case State::FIRMWAREUPDATE_ABORT:
    case State::FIRMWARECONFIRM:
    case State::FIRMWAREINSTALL:
        return true;
    default:
        return false;
    }
}

// As the Save button does, but without recalling the patch afterwards, so held notes carry on
FLASHMEM SysexStatus sysexSave(uint8_t bank, uint8_t slot, const char *name)
{
    if (!cardStatus)
        return SYSEX_NO_CARD;
    if (sysexBusy())
        return SYSEX_BUSY;
    if (bank >= BANKS_LIMIT)
        return SYSEX_BAD_SLOT;

    LockGuard lock(displayLock); // The display renders from the patch list
    patchRecallPending = false;
    sysexCheckPatchChanged();
    loadPatchNamesFromBank(bank); // savePatch() works on the list of the bank that's loaded
    const uint8_t count = patches[0].patchUID == 0 ? 0 : patches.size();
    if (slot > count || slot >= PATCHES_LIMIT)
    {
        loadPatchNamesFromBank(currentBankIndex);
        return SYSEX_BAD_SLOT;
    }
    if (slot == count && count > 0) // An empty bank already has this entry
        patches.push_back(PatchUIDAndName{0, EMPTYNAME});

    char oldName[sizeof(currentPatch.PatchName)];
    strlcpy(oldName, currentPatch.PatchName, sizeof(oldName));
    const uint32_t oldUID = currentPatch.UID;
    strlcpy(currentPatch.PatchName, name, sizeof(currentPatch.PatchName));
    // savePatch() loads the list again once it has saved, so the patch should be in it
    if (!savePatch(bank, slot) || slot >= patches.size() || patches[slot].patchUID != currentPatch.UID)
    {
        strlcpy(currentPatch.PatchName, oldName, sizeof(currentPatch.PatchName));
        currentPatch.UID = oldUID;
        loadPatchNamesFromBank(currentBankIndex); // savePatch() had taken the old patch out
        return SYSEX_WRITE_FAILED;
    }

    sysexBank = tempBankIndex = previousBankIndex = currentBankIndex = bank;
    sysexSlot = previousPatchIndex = currentPatchIndex = slot;
    storeLastBankToEEPROM(bank);
    storeLastPatchToEEPROM(slot);
    updatePatchnameAndIndex(currentPatch.PatchName, slot + 1, currentPatch.UID);
    setEncodersState(state);
    return SYSEX_OK;
}

// The UIDs of the patches in a bank, in the order loadPatchNamesFromBank() gives them. It isn't used
// here as it would replace the list of the current bank
FLASHMEM void sysexStartNames(uint8_t bank)
{
    sysexNamesBank = bank;
    sysexNamesPos = sysexNamesCount = sysexNamesFound = 0;
    sysexNames = SYSEX_NAMES_CHECK;

    char filename[30];
    concatBankAndFilename(bank, PATCH_INDEX_FILE_NAME, filename);
    File file = SD.open(filename);
    if (file)
    {
        DynamicJsonDocument doc(PATCH_INDEX_JSON_SIZE);
        const DeserializationError error = deserializeJson(doc, file);
        file.close();
        if (!error)
        {
            for (JsonPair p : doc.as<JsonObject>())
                if (sysexNamesCount < PATCHES_LIMIT)
                    sysexNamesUID[sysexNamesCount++] = p.value().as<uint32_t>();
            return;
        }
    }
    // No index: the order of the files
    File folder = SD.open(BANK_FOLDER_NAMES_SLASH[bank]);
    while (sysexNamesCount < PATCHES_LIMIT && (file = folder.openNextFile()))
    {
        if (strcmp(file.name(), PATCH_INDEX_FILE_NAME) != 0)
            sysexNamesUID[sysexNamesCount++] = strtoul(file.name(), NULL, 0);
        file.close();
    }
    folder.close();
}

// The next step of sending the names: one file each time
FLASHMEM void sysexServiceNames()
{
    if (!cardStatus)
    {
        sysexNames = SYSEX_NAMES_NONE;
        sysexResult(SYSEX_GET_NAMES, SYSEX_NO_CARD);
        return;
    }
    if (sysexNames == SYSEX_NAMES_CHECK)
    {
        if (sysexNamesPos < sysexNamesCount)
        {
            const uint32_t uid = sysexNamesUID[sysexNamesPos++];
            char filename[30];
            concatBankAndUID(sysexNamesBank, uid, filename);
            if (uid != 0 && SD.exists(filename))
                sysexNamesUID[sysexNamesFound++] = uid;
            return;
        }
        sysexNamesPos = 0;
        sysexNames = SYSEX_NAMES_SEND;
    }
    if (sysexNamesPos < sysexNamesFound)
    {
        const String name = getPatchName(sysexNamesBank, sysexNamesUID[sysexNamesPos]);
        SysexMessage m(SYSEX_NAME);
        m.add(sysexNamesBank);
        m.add(sysexNamesPos++);
        m.add(sysexNamesFound); // 128 is sent as 0
        m.addString(name.c_str());
        m.send();
        return;
    }
    sysexNames = SYSEX_NAMES_NONE;
    sysexResult(SYSEX_GET_NAMES, SYSEX_OK);
}

// Called from loop()
FLASHMEM void sysexService()
{
    if (sysexCheckPatchChanged() && sysexActive)
    {
        SysexMessage m(SYSEX_PATCH_CHANGED);
        m.add(sysexBank);
        m.add(sysexSlot);
        m.send();
    }
    if (sysexNames != SYSEX_NAMES_NONE)
        sysexServiceNames();
}

// The length of the string at data[pos], copied to name, or -1 if it isn't valid
FLASHMEM int sysexReadString(const uint8_t *data, size_t size, size_t pos, char *name, size_t nameSize)
{
    if (pos >= size)
        return -1;
    const uint8_t n = data[pos];
    if (n >= nameSize || pos + 1 + n > size)
        return -1;
    for (uint8_t i = 0; i < n; i++)
        name[i] = data[pos + 1 + i] >= 0x20 && data[pos + 1 + i] <= 0x7E ? data[pos + 1 + i] : ' ';
    name[n] = 0;
    return n;
}

FLASHMEM boolean sysexValuesValid(const uint8_t *values, uint8_t firstId, uint8_t count)
{
    for (uint8_t i = 0; i < count && firstId + i < SYSEX_COUNT; i++)
        if ((values[i * 2] << 7 | values[i * 2 + 1]) > SYSEX_PARAMETERS[firstId + i].max)
            return false;
    return true;
}

// Handler for usbMIDI. Nothing is changed unless the whole message is valid
FLASHMEM void sysexReceived(uint8_t *message, unsigned int size)
{
    if (midiDiscard)
        return; // Panic is flushing the MIDI inputs
    if (size < sizeof(SYSEX_HEADER) + 2 || memcmp(message, SYSEX_HEADER, sizeof(SYSEX_HEADER)) != 0)
        return; // For something else
    const uint8_t command = message[sizeof(SYSEX_HEADER)];
    const uint8_t *data = message + sizeof(SYSEX_HEADER) + 1;
    size -= sizeof(SYSEX_HEADER) + 2; // Now of the data
    boolean valid = data[size] == 0xF7; // Not if it was too long for the buffer
    for (unsigned int i = 0; i < size; i++)
        valid = valid && data[i] < 0x80;

    char name[sizeof(PatchStruct::PatchName)];
    SysexStatus status = SYSEX_BAD_MESSAGE;
    switch (command)
    {
    case SYSEX_HELLO:
        if (!valid || size != 0)
            return;
        sysexActive = true;
        sysexSendHello();
        return;
    case SYSEX_GET_PATCH:
        if (valid && size == 0)
            sysexSendPatch();
        return;
    case SYSEX_SET_PARAMETER:
        if (valid && size == 3)
        {
            if (data[0] < SYSEX_COUNT && sysexValuesValid(data + 1, data[0], 1))
            {
                sysexSetParameter(data[0], data[1] << 7 | data[2]);
                return; // Only a failure has a result
            }
            status = SYSEX_OUT_OF_RANGE;
        }
        break;
    case SYSEX_LOAD_PATCH:
    {
        const int n = valid ? sysexReadString(data, size, 0, name, sizeof(name)) : -1;
        const unsigned int pos = n + 1; // Of the number of parameters
        if (n >= 0 && pos < size && size == pos + 1 + data[pos] * 2)
        {
            if (!sysexValuesValid(data + pos + 1, 0, data[pos]))
                status = SYSEX_OUT_OF_RANGE;
            else if (sysexBusy())
                status = SYSEX_BUSY;
            else
            {
                sysexLoadPatch(name, data + pos + 1, data[pos]);
                status = SYSEX_OK;
            }
        }
        break;
    }
    case SYSEX_SAVE:
    {
        const int n = valid ? sysexReadString(data, size, 2, name, sizeof(name)) : -1;
        if (n >= 0 && size == 3u + n)
            status = sysexSave(data[0], data[1], name);
        break;
    }
    case SYSEX_GET_NAMES:
        if (valid && size == 1)
        {
            if (!cardStatus)
                status = SYSEX_NO_CARD;
            else if (data[0] >= BANKS_LIMIT)
                status = SYSEX_BAD_SLOT;
            else
            {
                sysexStartNames(data[0]);
                return; // The result follows the names
            }
        }
        break;
    }
    sysexResult(command, status);
}

#endif
