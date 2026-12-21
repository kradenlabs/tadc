# TADC : Sandbox

Unofficial fan project. Not affiliated with or endorsed by GLITCH Productions or Gooseworx.

Run **TADC - Sandbox.exe** on 64-bit Windows. Use Up or Down to select Sandbox, Story Mode or Multiplayer, then press Enter.

## Multiplayer

Use two PCs with the same game build on a trusted private network. LAN play has one guest slot and no password. The first guest to connect gets the slot.

1. Choose **Multiplayer → Host Local Game** to start a fresh sandbox as Pomni. Share the IPv4 address on the HUD or pause screen with your friend.
2. On the second PC, choose **Multiplayer → Join Local Game**. Type the host address with periods and press Enter to play as Jax.
3. Meet at the same gold ring outside and press **E** on both PCs to share the ride. Press **Esc**, then **T** to leave. If the host leaves, the session ends.

The host controls building, throwing balls and followers. Both players can explore, fly, jump and ride. Characters are fixed during LAN play. The session has no save or load. Solo saves stay separate.

If joining fails, check the address, that both PCs can reach each other and that the host allows the game on TCP port 42842 on the private network. An address of 127.0.0.1 only works on the same computer.

**Multiplayer → Quick Join** tries the [public server list](https://github.com/kradenlabs/tadc-ss/blob/main/public-servers.txt). Press Right on Quick Join to choose a server or R in the list to refresh. **Direct Connect** accepts an address and requests a code only for private servers. Public players can modify shared builds. See [server software and downloads](https://github.com/kradenlabs/tadc-ss) for hosting.

## Solo play

**Change characters** in either mode with Tab. Use Left and Right or number keys 1–8, then press Enter. You keep your position, and your previous character takes the other performer's place. Press Tab again to cancel.

**Double jump** in either mode by tapping Space once to jump and again in the air. For extra height, make the second jump near the top of the first one. Landing restores your air jump. While flying, hold Space to rise.

Look left or right from the starting point for the two sets of striped drums. Double jump from red to blue to purple to reach the pipes and balcony. The tent now has a 64-unit diameter. When loading older saves, the game moves outdoor objects and performers outward with the lawn.

## Lake and theme park

In Sandbox, pairs of performers take trips out of the tent, board rides, then walk home. Press **E** at a station to join a ride in progress. To bring a friend along, stand near them and press **F** before using **G**. Let them catch up at the station before boarding. Each ride has two companion places.

Walk out through the tent entrance behind the starting point. Facing away from the tent, follow the left path to the park or the right path to the lake. In Sandbox, **G** takes you directly to the fork. Close build mode first.

Stand at the gold boarding ring by the dock or a ride and press **E**. Turn off free flight before boarding. Each ride follows a fixed route. The **arrow keys** look around, **C** switches between first-person and third-person cameras, and **E** returns you to the station early.

| Attraction | Route |
|---|---|
| Swan Boat | Loop around the lake fountain |
| Sky Wheel | One revolution above the grounds |
| Star Carousel | Two turns on a rising and falling platform |
| Comet Coaster | A circuit over the hills of the elevated railway |

Finish the full trip to earn credit for a Story ride objective. If you exit early, board again to retry.

## Hallway and bedrooms

Walk through the big top toward the red-and-white canopy opposite the lawn entrance. Stand near the star door and press **E**. You can also press **H** to go straight to the hallway. In the hall, walk up to a portrait and press **E** to enter that room. The star door behind you returns to the hallway. The doors at both ends of the hall lead back to the tent.

| From the hall entrance | Left | Right |
|---|---|---|
| First pair | Pomni | Jax |
| Second pair | Ragatha | Kinger |
| Third pair | Zooble | Gangle |
| Fourth pair | Caine | Bubble |

Press **Q** inside a bedroom to try its special feature. **H** returns to the hall from a room or to the big top from the hall. Close build mode with **B** first. The doors and shortcuts work in both modes outside of story dialogue. Visiting the rooms leaves the current story objective intact.

The cast walks around the big top, chats, plays catch, and heads home through the hallway before returning to the ring. These routines continue in other rooms while you play. Press **Tab** to check everyone's location. In Story Mode, upcoming speakers stay available for their scenes.

In Sandbox, **E** gets a nearby performer's attention and **F** asks them to follow you through doors. Press **F** again to release them. They pause briefly before resuming their routine. A character you move in build mode also pauses before walking again. Props stay where you place them. **F5** saves placements across areas, character locations and followers. Conversations, routines and room effects are temporary. Older saves load their contents into the original big top and lawn.

## Story Mode

*The Lost Chord* spans seven chapters and 47 objectives. Investigate the applause coming from an empty audience, explore the upper pipes, choose who to trust with a mysterious film reel, and follow the trail through Mirror Lake and the theme park. Keep track of the colors on your ride tickets before the finale.

Highlight **Story Mode** on the title screen. **Enter** starts a new story. **C** continues the most recent checkpoint. The game writes your next objective, route and character to TADC.story after each completed objective. Starting over replaces that checkpoint when you complete the first objective. Continuing puts you at a safe starting point for your current section. After the finale, continue from the last checkpoint to try the other ending.

Turn until the gold marker is centered and follow the star. Press **E** nearby, then **Enter** to advance dialogue. Use **1** or **2** at choices. Use **1**, **2** and **3** at the bells and projector. For timing puzzles, press **E** as the white line crosses the gold strip. Missed attempts can be retried.

Leave through the door behind the starting position to reach the lawn. Jump onto the low block before jumping diagonally toward the higher one. If you fall from the pipes, return to the brass lift and press **E**. Building, flight, throwing, following and sandbox file controls are disabled in Story Mode.

**Esc** pauses the game. Press T while paused to return to the title. Your sandbox remains in memory until you exit the application. Use F5 in Sandbox to keep your build across sessions.

## Sandbox controls

There are no objectives, timers, or scores here. Use free flight to reach the pipes and balcony.

| Key | Action |
| --- | --- |
| WASD, Shift, Space | Move, sprint, jump. Tap Space again in midair to double jump |
| Arrows or right mouse drag | Turn and tilt the camera |
| V | Toggle flight. Space rises and Ctrl descends |
| E / F near a character | Talk / toggle following |
| X or left click | Throw a ball in the camera direction |
| B | Open or close build mode |
| Q / E in build mode | Choose a prop or character |
| C | Cycle through prop colors |
| X or left click in build mode | Place at the outlined spot. Selecting a character relocates them |
| Delete / Z in build mode | Remove the targeted prop / remove the last prop |
| F5 / F9 | Overwrite the local save / load the saved scene |
| R | Return the player to the starting point without clearing the build |
| M | Toggle sounds |
| Esc | Pause and show controls. Press End while paused to quit |

The placement marker follows the camera direction about three units ahead. Place blocks repeatedly to stack them. Try building steps to the elevated pipes or placing a spring at the bottom. The scene holds 200 placed props. Thrown balls are temporary, with up to 18 active at once.

**Saving** writes your character choice, props, other characters' positions and follow settings to TADC.save in the working directory. Load manually with F9 after restarting. There is no autosave. The player location and thrown balls are temporary. All animations are built in.

**Building from source** uses MinGW-w64 g++ and build-TADC.bat. The program uses a C++17 software renderer and Windows APIs. The character geometry and environments are interpretations of the supplied images. Some scenery is decorative, and followers use direct movement rather than obstacle navigation.
