# NIMBUS

<p align="center">
  <img src="pictures/title.gif" alt="NIMBUS's title screen on a POOM: a big sun rises and its rays turn, the letters N I M B U S drop in one by one with a bold shadow, a line draws under them, and Weather for your POOM appears">
</p>

<p align="center">
  <a href="https://jaychugstein.github.io/POOM-Apps/#Nimbus"><img src="https://jaychugstein.github.io/POOM-Apps/images/install.png" alt="Install on your POOM" width="200"></a>
</p>

**The weather, on your POOM, in its lights.**

NIMBUS turns your [POOM](https://github.com/The-POOM/the_poom) into a little weather station. It joins your Wi-Fi, finds your town, and shows what it's doing outside right now, the next 12 hours, and the next 3 and 5 days. It tells you when rain or snow is about to start or stop, how clean the air is, and when the weather office puts out a warning for your town. The nine lights play the sky: blue for a clear day with the sun in the corner, drops falling through them when it rains, flakes drifting down when it snows, and a white flash for every bolt of lightning.

<p align="center">
  <img src="pictures/skies.png" alt="Six POOMs showing NIMBUS: snow in Toronto, a thunderstorm in Miami with the screen and lights flashing white, sun in Phoenix, rain in Vancouver, fog in London and a clear night in Reykjavik">
</p>

**Version 1.2.1** · [The pages](#the-pages) · [Rain in the next hour](#rain-in-the-next-hour) · [Air quality](#air-quality) · [Weather warnings](#weather-warnings) · [The lights](#the-lights) · [Places](#places) · [Settings](#settings) · [Buttons](#buttons) · [Put it on your POOM](#put-it-on-your-poom) · [Questions](#questions)

## The pages

Press **Left** and **Right** to move between the pages.

- **NOW.** The temperature, today's high and low, what it's doing in words, what it feels like, the wind, and the chance of rain or snow. The weather picture moves: rain falls, snow drifts, the sun turns, and the stars twinkle at night. When rain or snow is on its way, or there's a weather warning, the words take turns with it.
- **WARNINGS.** Only there while a weather warning is out for your place. See [Weather warnings](#weather-warnings).
- **TODAY.** Feels like, wind and its direction, air quality, the chance of rain or snow, humidity, and the UV index. On a gusty day the wind's label takes turns with the gusts. Under them, a little sun travels from sunrise to sunset.
- **NEXT 12 HOURS.** A line of the temperature hour by hour, with bars for the chance of rain.
- **3 DAYS.** Today and the next two days, big and clear.
- **5 DAYS.** The week ahead, with a bar that shows how far each day's high and low are apart.

<p align="center">
  <img src="pictures/pages.png" alt="Four pages of NIMBUS on a POOM: Today, the next 12 hours, 3 days and 5 days">
</p>

## Rain in the next hour

NIMBUS looks at the next two hours in 15 minute steps. When it's dry and rain or snow is coming within the hour, the words on the NOW page take turns with a line like **Rain in 30 min** or **Snow soon**. When it's already coming down and it's about to stop, the line says **Dry in 45 min**. It rounds to 5 minutes, and it only counts rain or snow you'd notice, at least 0.1 mm in 15 minutes.

## Air quality

The TODAY page shows the air where you are, with a word for how good it is.

- **In Canada** it's the Air Quality Health Index, the 1 to 10+ scale Environment Canada and the news use. NIMBUS works it out itself, the same way Environment Canada does, from the last 3 hours of ozone, nitrogen dioxide and fine particles: **LOW** is 1 to 3, **MOD** 4 to 6, **HIGH** 7 to 10 and **V.HIGH** above 10.
- **Everywhere else** it's the US Air Quality Index, from 0 to 500: **GOOD** to 50, **MOD** to 100, **POOR** to 150 (not good for sensitive people), **BAD** to 200, **V.BAD** to 300, and **HAZARD** above that.

The numbers come from the CAMS air quality forecast, by way of Open-Meteo. It's a model of a wide area, about 45 km across in North America, so it won't match an air sensor on your street. It's good for seeing wildfire smoke or a smoggy day coming. NIMBUS checks it once an hour.

## Weather warnings

In **Canada** and the **United States**, NIMBUS checks every 10 minutes for warnings, watches and advisories for the exact spot of the place you're looking at.

- The **NOW** page's words take turns with the warning's name, with a little warning sign in front.
- A **WARNINGS** page appears after NOW. It shows the name as the weather office put it out, how serious it is (Environment Canada's yellow, orange or red, or the US weather service's severity turned into the same colours), and until when. Under that, the weather office's own words roll up slowly. If there's more than one, it moves on to the next by itself.
- The three lights by the buttons slowly breathe the warning's colour while you're on NOW or WARNINGS.
- When a new warning comes in, NIMBUS plays a little alarm (with sound on) and says so across the top.

The words are the weather office's own. Long ones are cut to fit the POOM, and end with **...**. For the whole thing, and to know for sure, go to [weather.gc.ca](https://weather.gc.ca) in Canada or [weather.gov](https://www.weather.gov) in the US. **Don't count on NIMBUS for your safety:** it only checks while it's open and on Wi-Fi.

Turn warnings off in **Settings**, under **Warnings**.

<p align="center">
  <img src="pictures/rain-air-warnings.png" alt="Three POOMs showing NIMBUS 1.2: Rain in 30 min on the NOW page in Penetanguishene, a Blizzard warning page for Sudbury with the lights by the buttons glowing red, and the TODAY page in Phoenix with the air at 158, BAD">
</p>

## The lights

The six lights under the d-pad show the sky. The three by the buttons show the temperature, from deep blue when it's freezing to red when it's hot. During a weather warning they breathe the warning's colour instead.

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
| **Warnings** | Weather warnings in Canada and the US. On or off |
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

**Where does the weather come from?** [Open-Meteo](https://open-meteo.com), a free weather service that needs no account and no key. Town search comes from Open-Meteo too, with place names from [GeoNames](https://www.geonames.org). Air quality is from the [Copernicus Atmosphere Monitoring Service](https://atmosphere.copernicus.eu) (CAMS), also by way of Open-Meteo.

**Where do the warnings come from?** In Canada, from [Environment and Climate Change Canada](https://weather.gc.ca), through its open [GeoMet](https://api.weather.gc.ca) service. In the US, from the [National Weather Service](https://www.weather.gov). Both are free and need no account. NIMBUS isn't endorsed by either of them.

**Why no warnings where I live?** For now NIMBUS only knows the weather offices of Canada and the US. Other places still get the weather, rain in the next hour and air quality.

**Why did Find me pick a city I'm not in?** It asks ipapi.co, ipwho.is or ip-api.com where your internet address is. That gives a rough location, and for many people it's the city where their internet company connects them. Type your town instead, and it shows up after a few letters.

**Where does the clock come from?** Every answer from the web says when it was sent, so NIMBUS sets its clock from that, to the second, and adds the offset for your place's time zone. Until the first answer comes in, it shows the time of the last weather it has.

**How often does it update?** The weather every 15 minutes while it's open, warnings every 10 minutes and air quality every hour. **Update now** in Settings gets it straight away. If the Wi-Fi drops, it keeps showing the last weather and marks it **OLD** or **NO WI-FI**.

**What does it save?** Your places, your settings and the last forecast, all on your POOM. Nothing else. Warnings and air quality are fetched fresh each time it opens.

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
| `main/wx.c` | Reads Open-Meteo's forecast and air quality, and the weather offices' warnings, and turns weather codes into words |
| `main/places.h` | The towns and cities in the list |
| `main/gfx.c`, `main/fonts.h` | Drawing, the lettering, and the pixel border round every screen |
| `main/main.c`, `main/hw.c` | Wi-Fi, the web, the POOM's screen, buttons, lights and buzzer |
| `test/run.c` | Runs NIMBUS on a computer with made-up weather, random button presses and network trouble, and checks that nothing on screen touches anything else or the border |

To run the tests on a computer: `sh test/build.sh`, then `/tmp/pcrun shots /tmp/shots`. `/tmp/pcrun units` checks the new readers on their own: warnings that ended or were cancelled, answers cut short, times with their offsets, rain across midnight, and the AQHI sums.

</details>

## Licence

MIT. See [LICENSE](LICENSE), and [CREDITS.md](CREDITS.md) for the work this is built on. Weather data by [Open-Meteo.com](https://open-meteo.com), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Location data based on [GeoNames](https://www.geonames.org), under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Air quality: contains modified Copernicus Atmosphere Monitoring Service information 2027 (the CAMS ENSEMBLE forecast, by way of Open-Meteo). Neither the European Commission nor ECMWF is responsible for any use that may be made of the information it contains. Warnings in Canada: Data Source: Environment and Climate Change Canada, under the [Environment and Climate Change Canada Data Servers End-use Licence](https://eccc-msc.github.io/open-data/licence/readme_en). Warnings in the US: the National Weather Service. Made by Jay Chugstein. Not an official POOM app, and not endorsed by any weather office.

NIMBUS uses the free Open-Meteo and ip-api.com services, which are for non-commercial use only. If you build something you sell from this code, you need their paid plans.
