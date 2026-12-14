# Dark Side Workstation

Stereo gitarplugin (VST3 for Windows) med modulasjon, 12-hodes tapeekko og op-amp-fuzz i boutique-pedalstil. Laget med JUCE.

## Venstre side: MOD & TAPE DELAY

Knottene gjør litt forskjellige ting i hver modus. Den blå teksten under hver knott viser hva den gjør akkurat nå.

| Knott | FLANGE/ROTARY og VIBE/PHASE | TAPE DELAY |
|---|---|---|
| **LEVEL** | Utgangsnivå (5 = samme nivå som inn) | Ekkonivå (det tørre signalet er uendret) |
| **BLEND** | Blander flanger mot rotary, eller vibe mot phaser | Velger hodemønster 1 til 12. De fire små lampene viser hvilke hoder som spiller |
| **DEPTH** | Intensitet | Delaytid, 25 til 400 ms mellom hodene. Tiden vises under knotten |
| **RATE** | Hastighet | Feedback, altså hvor mange repetisjoner |

**MODE**
- **FLANGE/ROTARY:** flanger i Electric Mistress-stil, blandet med en roterende høyttaler.
- **TAPE DELAY:** båndekko i Echorec-stil med fire avspillingshoder. Hodene ligger på 1, 2, 3 og 4 ganger hodeavstanden. Repetisjonene blir mørkere og litt mettet for hver runde, og hodene er spredt i stereo.
- **VIBE/PHASE:** fotocelle-vibe blandet med en 4-trinns phaser.

**Hodemønstrene (BLEND i TAPE DELAY)**

| Mønster | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Hoder | 1 | 2 | 3 | 4 | 1+2 | 2+3 | 3+4 | 1+3 | 2+4 | 1+2+3 | 2+3+4 | alle |

**DAW SYNC** låser delaytiden til tempoet i Cubase. Notelengden velges med de fire små knappene: 1/4, 1/8. (punktert åttendel), 1/8 eller TRIP (åttendelstriol). Punktert åttendel gir den galopperende "Run Like Hell"-rytmen. Med SYNC på er DEPTH dimmet, fordi tempoet bestemmer tiden.

**Fotbryter MOD / DELAY:** I TAPE DELAY slutter den bare å sende nytt signal inn på båndet, så ekkoene ringer naturlig ut.

## Høyre side: 1977 OP-AMP FUZZ

| Kontroll | Hva den gjør |
|---|---|
| **LEVEL** | Utgangsnivå. 5 er omtrent samme lydstyrke som uten fuzz, uansett hvor FUZZ står. |
| **FUZZ** | Gain og sustain fra to op-amp-trinn med diodeklipping. |
| **FILTER** | Myk lavpass-tonekontroll, fra rundt 450 Hz til 13 kHz. |
| **MID** | FLAT gir ingen endring. FULL gir +6 dB rundt 750 Hz, for solo. SCOOP gir -9 dB rundt 1 kHz, den klassiske "uthulte" kurven. |

## ORDER

**FUZZ → MOD/DLY** er vanlig rekkefølge. **MOD/DLY → FUZZ** sender modulasjonen inn i fuzzen og gir en mer aggressiv lyd.

## Presets

| Preset | Innstilling |
|---|---|
| **Breathe** | Fyldig vibe, uten fuzz. |
| **Time** | Tykk solo-fuzz og et diskré flerhodeekko (hode 1+2+3). |
| **Money** | Fuzz med fremhevet mellomtone og kort slapback. |
| **Us & Them** | Virvlende stereo-rotary. |
| **Shine On** | Rent signal og langsom, dyp phaser. |
| **Comfortably Numb** | Syngende lead-fuzz med FULL mid og rytmisk ekko (hode 2). |
| **Run Like Hell** | Punktert åttendel, synket til tempoet. |
| **Another Brick** | Flanger og fuzz som akkurat begynner å bryte opp. |

## Bygging med GitHub (som før)

1. Lag et nytt, tomt repository på GitHub.
2. Last opp alle filene. Mappen `.github/workflows/` må ligge i roten av repoet.
3. Gå til **Actions**, vent på grønt merke og last ned **Dark-Side-Windows**.

## Bygge selv på Windows

Med Visual Studio Community ("Desktop development with C++") og Git, i **Developer PowerShell for VS**:

```powershell
cmake -B build -A x64
cmake --build build --config Release --target DarkSide_VST3 DarkSide_Standalone
```

## Installere i Cubase

Kopier mappen **Dark Side Workstation.vst3** til `C:\Program Files\Common Files\VST3\` og start Cubase. En mono gitar på et stereospor sendes inn på begge sider, så effektene blir stereo.

## Tekniske detaljer

- Fuzzen kjører med 4x oversampling. Latensen er 6 samples (0,1 ms ved 48 kHz), alltid den samme, og Cubase kompenserer for den.
- Når delaytiden endres, glir båndhastigheten over til den nye tiden, som på en ekte båndmaskin.
- Bytte av MODE og ORDER gir en dipp på 8 ms i lyden, slik at det ikke klikker.

## Lisens og navn

JUCE er gratis under AGPLv3 eller med en egen JUCE-lisens. Til eget bruk er dette uproblematisk. Pluginen har ingen tilknytning til Keeley, Pink Floyd eller produsentene av utstyret som nevnes. Navnene brukes bare som beskrivelse av lydretning. "Dark Side Workstation" er navnet på en Keeley-pedal, så navnet bør byttes hvis pluginen skal deles bredt.
