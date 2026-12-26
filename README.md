# DRIFT — memory exchange

A speculative-design installation. DRIFT is a fictional wellness company that implants memories while you sleep, *the other third* of your life. To stock its shelves, it collects memories from visitors.

**Live:** https://idanattar.github.io/drift-exchange/

| File | What it is |
|---|---|
| `drift-collect.html` | The acquisition kiosk. A camera scan turns the visitor into a wireframe hologram, then a voice (Annabel, ElevenLabs) asks for a memory others would pay for. Hand gestures (MediaPipe): open hand to start, pinch-and-hold to record, swipe to skip. Speech is transcribed in the browser (Chrome Web Speech, English or Hebrew), filtered, and sold to DRIFT for $50–200. The machine grows colder with every memory. |
| `drift-board.html` | The memory exchange. Every approved memory drifts across the screen; one at a time surfaces with its price and lot number. Shown after each visit on the kiosk, and on a separate projector. `?kiosk=1` hides the pointer, `?visit=<session>` opens on one visitor's memories. |
| `kiosk/DRIFT-start.bat` | Windows launcher for the kiosk: Chrome full screen, camera/microphone allowed, sound on. |
| `kiosk/DRIFT-board.bat` | Windows launcher for the projector board. |
| `device/drift-device.ino` | Optional ESP32-2424S012C round touchscreen companion (USB, Web Serial). |
| `supabase/drift-schema.sql` | Table, row-level security and moderation trigger. The page key is the public anon key: it can only add memories and read approved ones. |

## Running it

- Use Chrome. Allow the camera and microphone once; on this site Chrome remembers it.
- Keys on the kiosk: `Enter` pinch · `Esc` swipe · `M` mouse mode · `D` hand view · `I` status line · `F` full screen · `R` reset.
- The visitor's photo never leaves the browser and is discarded at the end of each visit. Only the transcribed text is stored.
