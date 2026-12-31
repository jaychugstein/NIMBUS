# NIMBUS

<p align="center">
  <img src="pictures/title.gif" alt="NIMBUS's title screen on a POOM: a big sun rises and its rays turn, the letters N I M B U S drop in one by one with a bold shadow, a line draws under them, and Weather for your POOM appears">
</p>

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#Nimbus"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

**The weather, on your POOM, in its lights.**

NIMBUS turns your [POOM](https://github.com/The-POOM/the_poom) into a little weather station. It joins your Wi-Fi, finds your town, and shows what it's doing outside right now, the next 12 hours, and the next 3 and 5 days. The nine lights play the sky: blue for a clear day with the sun in the corner, drops falling through them when it rains, flakes drifting down when it snows, and a white flash for every bolt of lightning.

<p align="center">
  <img src="pictures/skies.png" alt="Six POOMs showing NIMBUS: snow in Toronto, a thunderstorm in Miami with the screen and lights flashing white, sun in Phoenix, rain in Vancouver, fog in London and a clear night in Reykjavik">
</p>

**Version 1.1** · [The pages](#the-pages) · [The lights](#the-lights) · [Places](#places) · [Settings](#settings) · [Buttons](#buttons) · [Put it on your POOM](#put-it-on-your-poom) · [Questions](#questions)

## The pages

Press **Left** and **Right** to move between five pages.

- **NOW.** The temperature, today's high and low, what it's doing in words, what it feels like, the wind, and the chance of rain or snow. The weather picture moves: rain falls, snow drifts, the sun turns, and the stars twinkle at night.
- **TODAY.** Feels like, wind and its direction, gusts, the chance of rain or snow, humidity, and the UV index. Under them, a little sun travels from sunrise to sunset.
- **NEXT 12 HOURS.** A line of the temperature hour by hour, with bars for the chance of rain.
- **3 DAYS.** Today and the next two days, big and clear.
- **5 DAYS.** The week ahead, with a bar that shows how far each day's high and low are apart.

<p align="center">
  <img src="pictures/pages.png" alt="Four pages of NIMBUS on a POOM: Today, the next 12 hours, 3 days and 5 days">
</p>

## The lights

The six lights under the d-pad show the sky. The three by the buttons show the temperature, from deep blue when it's freezing to red when it's hot.

| The sky | The lights |
| --- | --- |
| Clear day | Blue sky, with the sun glowing orange in the corner |
| Clear night | Dark blue, with a star twinkling now and then |
| Sun and cloud | Blue sky, with clouds drifting across, faster when it's windy |
| Cloudy and fog | Soft grey that slowly rolls |
| Rain | Drops falling down through the lights, faster in a downpour |
| Snow | White flakes drifting slowly down |
| Freezing rain and hail | Drops with icy sparkles |
| Thunderstorm | Dark purple, then a white flash on the lights and the screen with every bolt, and the thunder rolls in a moment later |

On the 3 and 5 day pages, the lights show tomorrow's sky, softly.

### The light show

<p align="center">
  <img src="pictures/light-show.gif" alt="The light show on a POOM: Blue sky, Sun and cloud, Starry night, Cloudy, Fog, Rain, Downpour, Lightning, Snow and Freezing rain, each on the screen and in the lights">
</p>

Open **Settings** and pick **Light show** to see every sky NIMBUS knows, one after another: Blue sky, Sun and cloud, Starry night, Cloudy, Fog, Rain, Downpour, Lightning, Snow and Freezing rain. **Left** and **Right** skip through them, and **B** goes back. It plays even when the lights are switched off in Settings, because you asked for it.

## Places

NIMBUS keeps up to six places. **Up** and **Down** switch between them, and it fetches the others ahead of time so they're ready.

- **Type a town** finds anywhere. After three letters, matching towns show under the keys and fill in as you type, with towns in your own country first. Press **Down** to reach them, **Left** and **Right** to flip through them, and **A** to add one.
- **Find me** guesses from your internet connection. That often points to your internet company's nearest big city, so it can be a few towns off. If it is, press **B** and type your town.
- **Pick from a list** has 115 towns and cities across Canada, the United States, the UK and Ireland, Australia and New Zealand, and the rest of the world.

<p align="center">
  <img src="pictures/town-search.png" alt="NIMBUS on a POOM: Hali typed on the keyboard, and Halifax, Nova Scotia showing under the keys as the first of three towns">
</p>

## Settings

Press **A** on the weather to open **Settings**.

| Setting | What it does |
| --- | --- |
| **Places** | Add, pick or remove places |
| **Units** | °C or °F |
| **Clock** | 12 or 24 hour |
| **Sound** | Thunder, raindrops, birds on a sunny morning, and button clicks. On or off |
| **Lights** | The lights show the weather. On or off |
| **Brightness** | How bright the lights are: Low, Medium or High |
| **Light show** | Every sky, in the lights |
| **Screen** | Dims after 2 minutes with no buttons pressed, or stays bright |
| **Wi-Fi** | Join another network |
| **Update now** | Get the newest weather now |
| **About** | Who made it and where the weather comes from |

## Buttons

| Button | What it does |
| --- | --- |
| **A** (the outer button) | Settings, or pick |
| **B** (the inner button) | Back. On the weather, it asks if you want to leave |
| **Left** and **Right** | The next or last page |
| **Up** and **Down** | Switch places |
| **Hold Left + A + B for 3 seconds** | Back to the POOM's menu, from anywhere |

## Put it on your POOM

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#Nimbus"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

1. Open **[the install page](https://jaychugstein.github.io/POOM-Apps/#Nimbus)** in **Chrome or Edge** on a computer.
2. Switch your POOM off and plug it in, using its right-side port. Hold **A** while you switch it on.
3. Click **Install** under NIMBUS, and pick **USB JTAG/serial debug unit**.
4. Switch the POOM off and on. NIMBUS starts.

To open it again later: **THE GAMER**, then **GAME SLOT**, then **PLAY CURRENT GAME**. Your POOM needs firmware 1.0.19 or newer.

**To keep it on your SD card**, click **Put it on my SD card** on the install page instead. It goes in the **JC Collection** folder. Then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN**, then **JC Collection**, and pick it.

**Got an SD card reader?** Copy `release/Nimbus.bin` into the card's `apps` folder, then open **THE GAMER**, **GAME SLOT**, **LOAD NEW BIN** and pick it.

## Questions

**Does it need Wi-Fi?** Yes, to get the weather. If your POOM already knows your Wi-Fi, NIMBUS uses it. If not, pick your network and type the password once. A network that works is saved in the POOM's own settings.

**Where does the weather come from?** [Open-Meteo](https://open-meteo.com), a free weather service that needs no account and no key. Town search comes from Open-Meteo too, with place names from [GeoNames](https://www.geonames.org).

**Why did Find me pick a city I'm not in?** It asks ipapi.co, ipwho.is or ip-api.com where your internet address is. That gives a rough location, and for many people it's the city where their internet company connects them. Type your town instead, and it shows up after a few letters.

**How often does it update?** Every 15 minutes while it's open. **Update now** in Settings gets it straight away. If the Wi-Fi drops, it keeps showing the last weather and marks it **OLD** or **NO WI-FI**.

**What does it save?** Your places, your settings and the last forecast, all on your POOM. Nothing else.

**Can I add a seventh place?** Six is the most. Remove one in **Places** first.

**It's too bright at night.** Set **Brightness** to **Low**, switch **Lights** off, or let the **Screen** dim.

<details>
<summary>For tinkerers</summary>

You need [ESP-IDF](https://github.com/espressif/esp-idf) 6.1, the version the POOM uses.

```
idf.py set-target esp32c5
idf.py build
```

The app is `build/nimbus.bin`. It runs from the POOM's game slot.

| File | What's in it |
| --- | --- |
| `main/ui.c` | Every screen, the buttons, the lights and the sounds |
| `main/art.c` | The weather pictures and the title |
| `main/wx.c` | Reads Open-Meteo's forecast and turns weather codes into words |
| `main/places.h` | The towns and cities in the list |
| `main/gfx.c`, `main/fonts.h` | Drawing, the lettering, and the pixel border round every screen |
| `main/main.c`, `main/hw.c` | Wi-Fi, the web, the POOM's screen, buttons, lights and buzzer |
| `test/run.c` | Runs NIMBUS on a computer with made-up weather, random button presses and network trouble, and checks that nothing on screen touches anything else or the border |

To run the tests on a computer: `sh test/build.sh`, then `/tmp/pcrun shots /tmp/shots`.

</details>

## Licence

MIT. See [LICENSE](LICENSE), and [CREDITS.md](CREDITS.md) for the work this is built on. Weather data by [Open-Meteo.com](https://open-meteo.com), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Location data based on [GeoNames](https://www.geonames.org), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Made by Jay Chugstein. Not an official POOM app.

NIMBUS uses the free Open-Meteo and ip-api.com services, which are for non-commercial use only. If you build something you sell from this code, you need their paid plans.
