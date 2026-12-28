# SID - Status Indicator Display

This [repository](https://sid.out-a-ti.me) holds the most current firmware for CircuitSetup's magnificent [SID](https://circuitsetup.us/product/delorean-time-machine-status-indicator-display-sid/) kit. The SID, also known as "Field Containment System Display", is an important part of Doc Brown's Delorean Time Machine.

The hardware is available [here](https://circuitsetup.us/product/delorean-time-machine-status-indicator-display-sid/). The SID replica can be used stand-alone or in connection with CircuitSetup's [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/). It's made of metal and perfectly fit for mounting in an actual Delorean. A testament to its build quality and accuracy is the fact that it is used in the **movie-based, official musicals on tour** (2024-2026).

![mysid](img/mysid.jpg)

| [![Watch the video](https://img.youtube.com/vi/1HX0PiZ1YL0/0.jpg)](https://youtu.be/1HX0PiZ1YL0) |
|:--:|
| Click to watch the video |

Features include
- movie accurate idle patterns
- [Time Travel](#time-travel) sequence, triggered by button, [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/) or via [Home Assistant](#home-assistant--mqtt)
- [IR remote controlled](#ir-remote-control); can learn keys from third-party remote
- [Spectrum Analyzer](#spectrum-analyzer) mode via built-in microphone
- advanced network-accessible [Web Portal](#the-web-portal) for <!--remote control and-->setup (http://sid.local)
- [Wireless communication](#bttf-network-bttfn) with [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/); used for synchronized time travels, speed-adapted patterns, alarm, night mode, fake power, remote control of SID through TCD keypad and [remote controlling](#remote-controlling-the-tcds-keypad) the TCD keypad.
- [Home Assistant](#home-assistant--mqtt) (MQTT) support
- [*Siddly*](#siddly) and [*Snake*](#snake) games
- built-in OTA installer for firmware updates
- &#128007; &#129370; &#129370; &#127381;

>The [A10001986 repository](https://sid.out-a-ti.me) is the upstream source for CircuitSetup's releases. There are no differences between A10001986 and CircuitSetup releases of the same version.

For information on updating the firmware of your SID, see [here](#firmware-installation--firmware-update).

#### What's new in version 2.01?

Version 2.01 will be released in the first week of January 2027.
<!--
- A new feature of the Web Portal named "[Dash Board](#the-dash-board)" for remote controlling the SID is introduced.
- Support for TCD "Dialogs" was added.
- The startup animation is now optional.
- MQTT messages to be displayed can now contain all ASCII chars.
- More robost WiFi connect process when all props are powered on at the same time and in case of DHCP timeouts.
- Future firmware updates can be done through SD card, without WiFi.
-->

#### What's new in 2.00

- Re-arrange WiFi Configuration page for a better user experience
- BTTFN: "Hostname of TCD" now defaults to "timecircuits" instead of being empty. As a result, a factory-fresh FC now connects to a TCD in the network without any user configuration changes.
- IR command sequence ```*123456ok``` now only deletes SID-AP password, and ```*123457ok``` deletes static IP config. Both lead to a reboot if applicable.
- IR command sequence ```*697159ok```, when entered twice, resets all settings to factory defaults.

## Initial Setup

**Some features of your SID require an SD card.** The first step is therefore to put a **good-quality** ("endurance", "industrial", "long life", ...) **and empty microSD card into the card slot**. The SD card must be inserted before powering up the SID. It is not recognized if inserted while the SID is running. Furthermore, do not remove the SD card while the SID is powered.

>SD/SDHC/SDXC cards up to 32GB are supported. The card needs to be FAT32-formatted (not exFAT). Transcend, Sandisk Industrial and Ultra, Verbatim Premium and Samsung Pro Endurance SDHC cards usually work fine. Some SD cards might not be recognized due to off-specs initialization quirks. SDUC cards are not supported.

The second step is to establish access to the SID's configuration website ("Web Portal") in order to configure your SID:

- Power up your SID and wait a few seconds.
- Connect your computer or handheld device to the WiFi network "SID-AP".
- Navigate your browser to http://sid.local or http://192.168.4.1 to enter the Web Portal.

### Connecting to a WiFi network

Your SID knows two ways of WiFi operation: Either it creates its own WiFi network or it connects to a pre-existing WiFi network.

As long as your SID is unconfigured, it creates its own WiFi network named "SID-AP". This mode of operation is called "**Access point mode**" or **"AP-mode"**. In this mode, computers/handhelds can connect to your SID in order to access the Web Portal, but ways of communication end right here. There is no inter-prop-communication ([BTTFN](#bttf-network-bttfn)) and no [HA/MQTT](#home-assistant--mqtt).

![APmode](img/apmode.png)

It is ok to leave it in AP-mode, predominantly if used stand-alone. To keep operating your SID in AP-mode, simply _do not configure_ a WiFi network connection as described below.

<details>
<summary>More...</summary>

>Please do not leave computers/handhelds permanently connected to the SID in AP-mode. These devices might think they are connected to the internet and therefore hammer your SID with DNS and HTTP requests which might lead to disruptions.

>If you wish for your device to remain in AP-mode, please select a suitable WiFi channel on the Web Portal's "WiFi Configuration" page. See [here](#-wifi-channel).

> In AP-mode, the SID can switch off WiFi to save power. See [here](#wifi-power-saving-features).

</details>

#### Home setup with a pre-existing local WiFi network

In this case, you can connect your SID to your home WiFi network. This allows for inter-prop-communication ([BTTFN](#bttf-network-bttfn)) and [HA/MQTT](#home-assistant--mqtt).

![STAmode-home](img/stamode-home.png)

Click on "WiFi Configuration" and either select a network from the top of the page or enter a WiFi network name (SSID), and enter your WiFi password. After saving the WiFi network settings, your SID reboots and tries to connect to your selected WiFi network.

<details>
<summary>More...</summary>
  
>If there are several APs with identical SSID nearby, you can select a specific AP by its BSSID (AP's MAC address). You can either manually find out your AP's BSSID and enter it or have it filled out automatically: Click "Scan for networks", then "Show all APs". If you click on an AP, its BSSID will be copied into BSSID field in the form below. To see which AP is which, hover over the name to see its BSSID as a tooltip.

>Your SID requests an IP address via DHCP, unless you entered valid data in the fields for static IP addresses (IP, gateway, netmask, DNS). If the device is inaccessible as a result of incorrect static IPs, wait until it has completed its startup sequence, then type ```*123457ok``` on the IR remote; static IP data will be deleted and the device will return to DHCP after rebooting.

</details>

If the SID fails to connect, it falls back to AP-mode. You can trigger another connection attempt by entering ```*77ok``` on the IR remote control.

#### Places without a WiFi network

In this case and with no [Time Circuits Display](https://circuitsetup.us/product/complete-time-circuits-display-kit/) at hand, keep your SID operating in AP-mode.

If you have a TCD, you can connect your SID to the TCD's own WiFi network: 

![STAmode-car](img/stamode-car.png)

This setup is meant for cars, but suitable for any place with no WiFi network. See [here](#car-setup) for details.

After completing WiFi setup, your SID is ready for use; you can also continue configuring it to your personal preferences through the Web Portal.

## The Web Portal

The "Web Portal" is the SID's configuration web site. <!-- It features a Dash Board for remote control and provides pages to configure your SID. -->

| ![The Web Portal](img/cpm.png) |
|:--:| 
| *The Web Portal's main page* |

It can be accessed as follows:

#### If SID is in AP mode

- Connect your computer or handheld device to the WiFi network "SID-AP".
- Navigate your browser to http://sid.local or http://192.168.4.1 to enter the Web Portal.
- (For proper operation, please disconnect your computer or handheld from SID-AP when you are done with configuring your SID. These devices can cause high network traffic, resulting in severe performance penalties.)

#### If SID is connected to a WiFi network

- Connect your handheld/computer to the same (WiFi) network to which the SID is connected, and
- navigate your browser to http://sid.local  <details><summary>More...</summary>

  >Accessing the Web Portal through this address requires the operating system of your handheld/computer to support Bonjour/mDNS: Windows 10 version TH2     (1511) [other sources say 1703] and later, Android 13 and later; MacOS and iOS since the dawn of time.

  >If connecting to http://sid.local fails due to a name resolution error, you need to find out the SID's IP address: Type ```*90ok``` on the remote control; the IP address will be shown on the display. Then, on your handheld or computer, navigate to http://a.b.c.d (a.b.c.d being the IP address as shown on the SID's display) in order to enter the Web Portal.</details>

In the main menu, click on "Settings" to configure your SID. 

| [<img src="img/cps-frag.png">](img/cp_setup.png) |
|:--:| 
| *Click for full screenshot* |

A full reference of the Web Portal is [here](#appendix-a-the-web-portal).

## Basic Operation

When the SID is idle, it shows an _idle pattern_. There are various idle patterns to choose from, selected by entering ```*10ok``` through ```*14ok``` on the IR remote. Idle patterns #0 through #3 differ in update interval and/or maximum peak. If an SD card is present, the chosen setting will be persistent across reboots.

If the option **_Adhere strictly to movie patterns_** is set (which is the default), idle patterns #0 through #3 (```*10ok``` - ```*13ok```) will only consist of patterns extracted from the movies (plus some interpolations); this also applies when the pattern follows [TCD-provided speed](#-adapt-patterns-0-3-to-tcd-provided-speed). If this option is unset, random variations are shown, which is less boring, but also less accurate.

For ways to trigger a time travel, see [here](#time-travel).

The main means of control is the supplied IR remote control. If a TCD is connected through [BTTF-Network](#bttf-network-bttfn), the SID can also be controlled through the TCD's keypad.

### IR Remote Control

Your SID comes with an IR remote control included. This remote works out-of-the-box and needs no setup. 

| ![Supplied IR remote control](img/irremote.jpg) |
|:--:| 
| *The SID's standard IR remote control* |

Control through the IR remote works through single-key presses and command sequences.
- Single key actions are triggered by pressing keys ```0```-```9```, ```Arrow up```, ```Arrow down```, ```Arrow left``` or ```Arrow right```.
- Command sequences are started by pressing ```*``` followed by a numerical code, and concluded by ```ok```. ```#``` aborts command sequence entry (for example, in case of mistyping).

Each time you press a key on the remote, an IR feedback LED will briefly light up. This LED is located at the bottom of the circuit board.

Apart from the feedback LED, your SID will also show some feedback signals on its main display:
- By default, when initiating a command sequence by pressing ```*```, SID will clear the top-most row of red LEDs and acknowledge each key pressed afterwards by lighting up another red LED. This kind of feedback can be disabled using command sequence ```*63ok``` or in the Web Portal.
- By default, after executing a command, SID will show a "success" signal. This kind of feedback can be disabled using command sequence ```*62ok``` or in the Web Portal.
- If a command was unsuccessful or not recognized, a "bad input" signal will be shown.

See [here](#appendix-b-led-signals) for a list of signals.

### IR Learning

Your SID can learn the codes of another IR remote control. In order to be compatible, that other remote control must use a carrier signal frequency of 38kHz (which is the most common frequency), send a unique and fixed code for each specific button, and send this code exactly once per key press. Some remote controls, especially ones for TVs, send keys repeatedly and/or send different codes alternately. Such remotes (or these specific keys) cannot be used.

> [!TIP]
> Usually, home entertainment IR remote controls send repeated codes when pressing the volume keys, and alternate codes for some number keys (in most cases 1 and 2) for using them for entering 2-digit channel numbers. If you have trouble finding a remote that works, a solution can be to use a programmable IR remote with a suitable layout, to program it with working codes from an existing IR remote (which keys those codes come from is unimportant, you can freely map them to keys on your programmable IR remote), and then have the SID learn the keys from said programmable IR remote. 

IR learning can be initiated by entering ```*987654ok``` on the standard IR remote.

>Alternatively, IR learning can be started by pressing and holding a connected [Time Travel](#time-travel) button for a few seconds (while the option **_TCD connected by wire_** in the Web Portal is unchecked).

When IR learning is started, the SID stops what it is currently doing and the display guides you through the learning process by showing the key to press next. Each key is prompted twice to sort out unsuitable remote controls. The process starts by showing "0" (and the left half of the red LED row). At this point, press ```0``` on your IR remote control. Next, the SID will show "0" again, this time with the right half of the red LED row. Now press ```0``` again. If the received IR codes match, the SID will proceed to the next key. If a key fails verification, ie if the codes sent on first and second key press don't match, the SID will abort and show "ERROR".

The keys are prompted in the following order:

```0``` - ```1``` - ```2``` - ```3``` - ```4``` - ```5``` - ```6``` - ```7``` - ```8``` - ```9``` - ```*``` - ```#``` - ```Arrow up``` - ```Arrow down``` - ```Arrow left``` - ```Arrow right``` - ```OK``` 

If your remote control lacks the ```*``` (starts command sequence) and ```#``` (aborts command sequence) keys, you can use any other key, of course. ```*``` could be eg. "menu" or "setup", ```#``` could be "exit" or "return".

If no key is pressed for 20 seconds, the learning process aborts (as does briefly pressing the Time Travel button): The keys already learned are forgotten and nothing is saved.

To make the SID forget a learned IR remote control, type ```*654321ok```.

### Locking IR Control

You can have your SID ignore IR commands from any IR remote control (be it the supplied one, be it one you had your SID learn) by entering ```*71ok```. After this sequence, the SID will ignore all IR commands until ```*71ok``` is entered again. The purpose of this function is to enable you to use the same remote for your SID and other props.

The status of the IR lock is saved 10 seconds after its last change, and is persistent across reboots.

In order to only disable the supplied IR remote control, check the option **_Disable supplied IR remote control_** in the [Web Portal](#-disable-supplied-ir-remote-control). In that case, any learned remote will still work.

### Remote Control Reference

<table>
    <tr>
     <td align="center" colspan="3">Single key actions</td>
    </tr>
    <tr>
     <td align="center"><code>1</code><br>Games: New game<br><br></td>
     <td align="center"><code>2</code><br>-<br><br></td>
     <td align="center"><code>3</code><br>-<br><br></a></td>
    </tr>
    <tr>
     <td align="center"><code>4</code><br>-<br><br></td>
     <td align="center"><code>5</code><br>Games: Pause<br><br></td>
     <td align="center"><code>6</code><br>-<br><br></td>
    </tr>
    <tr>
     <td align="center"><code>7</code><br>-<br><br></td>
     <td align="center"><code>8</code><br>-<br><br></td>
     <td align="center"><code>9</code><br>Refill Plutonium<sup>2</sup><br>Games: Quit</td>
    </tr>
    <tr>
     <td align="center"><code>*</code><br>Start command sequence<br><br></td>
     <td align="center"><code>0</code><br><a href="#time-travel">Time Travel</a><br>Siddly: Fall down</td>
     <td align="center"><code>#</code><br>Abort command sequence<br><br></td>
    </tr>
    <tr>
     <td align="center"></td>
     <td align="center"><code>&#8593;</code><br>Increase Brightness<br>Siddly: Rotate<br>Snake: Up</td>
     <td align="center"></td>
    </tr>
    <tr>
     <td align="center"><code>&#8592;</code><br>Games: Left</td>
     <td align="center"><code>ok</code><br>Execute command</td>
     <td align="center"><code>&#8594;</code><br>Games: Right</td>
    </tr>
    <tr>
     <td align="center"></td>
     <td align="center"><code>&#8595;</code><br>Decrease Brightness<br>Games: Down</td>
     <td align="center"></td>
    </tr>
</table>

<table id='special_key_sequences'>
    <tr>
     <td align="center" colspan="3">Command sequences</td>
    </tr>
    <tr><td>Function</td><td>Code on remote</td><td>Code on TCD</td></tr>
    <tr>
     <td align="left">Default idle pattern</td>
     <td align="left"><code>*10ok</code></td><td><code>6010</code></td>
    </tr>
    <tr>
     <td align="left">Idle pattern 1</td>
     <td align="left"><code>*11ok</code></td><td><code>6011</code></td>
    </tr>
    <tr>
     <td align="left">Idle pattern 2</td>
     <td align="left"><code>*12ok</code></td><td><code>6012</code></td>
    </tr>
    <tr>
     <td align="left">Idle pattern 3</td>
     <td align="left"><code>*13ok</code></td><td><code>6013</code></td>
    </tr>
     <tr>
     <td align="left">Idle pattern 4</td>
     <td align="left"><code>*14ok</code></td><td><code>6014</code></td>
    </tr>
    <tr>
     <td align="left">Switch to idle mode</td>
     <td align="left"><code>*20ok</code></td><td><code>6020</code></td>
    </tr>
    <tr>
     <td align="left">Start Spectrum Analyzer</td>
     <td align="left"><code>*21ok</code></td><td><code>6021</code></td>
    </tr>
    <tr>
     <td align="left">Start Siddly game</td>
     <td align="left"><code>*22ok</code></td><td><code>6022</code></td>
    </tr>
    <tr>
     <td align="left">Start Snake game</td>
     <td align="left"><code>*23ok</code></td><td><code>6023</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable "<a href="#-adhere-strictly-to-movie-patterns">strictly movie patterns</a>"</td>
     <td align="left"><code>*60ok</code></td><td><code>6060</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable peaks in Spectrum Analyzer</td>
     <td align="left"><code>*61ok</code></td><td><code>6061</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable "mirrored" Spectrum Analyzer</td>
     <td align="left"><code>*64ok</code></td><td><code>6064</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable positive IR feedback</td>
     <td align="left"><code>*62ok</code></td><td><code>6062</code></td>
    </tr>
    <tr>
     <td align="left">Enable/disable IR command entry feedback</td>
     <td align="left"><code>*63ok</code></td><td><code>6063</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#locking-ir-control">Disable/Enable</a> IR remote commands</td>
     <td align="left"><code>*71ok</code></td><td><code>6071</code></td>
    </tr>
    <tr>
     <td align="left"><a href="#wifi-power-saving-features">Re-enable WiFi</a> or re-try to <a href="#home-setup-with-a-pre-existing-local-wifi-network">connect to WiFi</a><sup>1</sup></td>
     <td align="left"><code>*77ok</code></td><td>-</td>
    </tr>
    <tr>
     <td align="left">Display current IP address</td>
     <td align="left"><code>*90ok</code></td><td><code>6090</code></td>
    </tr>
    <tr>
     <td align="left">Enter <a href="#remote-controlling-the-tcds-keypad">TCD keypad remote control mode</a><sup>1</sup></td>
     <td align="left"><code>*96ok</code></td><td><code>6096</code></td>
    </tr>
    <tr>
     <td align="left">Quit <a href="#remote-controlling-the-tcds-keypad">TCD keypad remote control mode</a></td>
     <td align="left"><code>#</td><td><code>6097</code></td>
    </tr>
   <tr>
     <td align="left">Set brightness level (00-15)</td>
     <td align="left"><code>*400ok</code> - <code>*415ok</code></td><td><code>6400</code> - <code>6415</code></td>
    </tr>
    <tr>
     <td align="left">Disable <a href='#car-setup'>car mode</a><sup>1</sup></td>
     <td align="left"><code>*990ok</code></td><td><code>6990</code></td>
    </tr>
    <tr>
     <td align="left">Enable <a href='#car-setup'>car mode</a><sup>1</sup></td>
     <td align="left"><code>*991ok</code></td><td><code>6991</code></td>
    </tr>
    <tr>
     <td align="left">Reboot the device<sup>1</sup></td>
     <td align="left"><code>*64738ok</code></td><td><code>6064738</code></td>
    </tr>
    <tr>
     <td align="left">Toggle firmware update signals at power-up</td>
     <td align="left"><code>*53281ok</code></td><td><code>6053281</code></td>
    </tr>
     <tr>
     <td align="left">Delete SID-AP password<sup>1</sup></td>
     <td align="left"><code>*123456ok</code></td><td><code>6123456</code></td>
     </tr>
    <tr>
     <td align="left">Delete static IP configuration<sup>1</sup></td>
     <td align="left"><code>*123457ok</code></td><td><code>6123457</code></td>
     </tr>
    <tr>
     <td align="left">Start IR remote <a href="#ir-learning">learning process</a><sup>1</sup></td>
     <td align="left"><code>*987654ok</code></td><td><code>6987654</code></td>
    </tr>
    <tr>
     <td align="left">Delete learned IR remote control<sup>1</sup></td>
     <td align="left"><code>*654321ok</code></td><td><code>6654321</code></td>
    </tr>
</table>

1: Not supported through HA/MQTT [_INJECT_](#the-inject_x-command) command<br/>
2: Refills the "Plutonium Chamber". Requires TCD (3.27+) and [Dash Gauges](https://dg.out-a-ti.me).

[Here](CheatSheet.pdf) is a cheat sheet for printing or screen-use.

## Time Travel

To travel through time, type ```0``` on the remote control. The SID will play its time travel sequence.

You can also connect an external Time Travel button to your SID; the button must connect "TT" to "3.3V" on the "Time Travel" connector. Pressing this button briefly will trigger a time travel.

Other ways of triggering a time travel are available if a [Time Circuits Display](#connecting-a-time-circuits-display) is connected.

## Spectrum Analyzer

The spectrum analyzer (or rather: frequency-separated vu meter) works through a built-in microphone. This microphone is located behind the right-hand side center hole of the enclosure.

There are two variations of the Spectrum Analyzer: Traditional and "mirrored". The **_Mirrored Spectrum Analyzer_** option in the Web Portal selects between those two, as does typing ```*64ok``` on the remote.

Sticky peaks are optional, they can be switched on/off in the Web Portal and by typing ```*61ok``` on the remote.

If an SD card is present, your SID will start the spectrum analyzer upon power-up if it was on for at least 15 seconds before power-down.

## Games

### Siddly

Siddly is a simple game where puzzle pieces of various shapes fall down from the top. You can slide them left and right, as well as rotate them while they are falling. When the piece lands at the bottom, a new piece will appear at the top and start falling down. If a line at the bottom is completely filled with fallen pieces or parts thereof, that line will be cleared, and everything piled on top of that line will move down. The target is to keep the pile at the bottom as low as possible; the game ends when the pile is as high as the screen and no new piece has room to appear. I think you get the idea. Note that the red LEDs at the top are not part of the playfield (but show a level-progress bar instead), the field only covers the yellow and green LEDs, and that similarities of Siddly with computer games, especially older ones, exist only in your imagination.

### Snake

Snakes like apples (at least so I have heard). You control a snake that feels a profound urge to eat apples. After each eaten apple, the snake grows, and a new apple appears. Unfortunately, snakes don't like to hit their heads, so you need to watch out that the snake's head doesn't collide with its body.

<!--
## The Dash Board

The Dash Board is a page on the Web Portal that allows controlling many of the SID's features, such as triggering a Time Travel, selecting the idle sequence, switch between Idle and Spectrum Analyzer, and more. 

| [<img src="img/db.png">](img/db_full.png) |
|:--:| 
| *Click for full screenshot* |

Remarks:
- A red "X" after clicking a button means a feature is unavailable at the time or the action failed.
- If you see a padlock and a "reload" symbol, the Dash Board is locked and you need to reload the page in order to unlock it. 
-->

## Connecting a Time Circuits Display

### BTTF-Network ("BTTFN")

The TCD can communicate with the SID wirelessly, via the built-in "**B**asic-**T**elematics-**T**ransmission-**F**ramework" over WiFi. It can send out information about a time travel and an alarm, and the SID queries the TCD for speed and some other data. Furthermore, the TCD's keypad can be used to remote-control the SID.

| [![Watch the video](https://img.youtube.com/vi/u9oTVXUIOXA/0.jpg)](https://youtu.be/u9oTVXUIOXA) |
|:--:|
| Click to watch the video |

BTTFN requires the props all to be connected to the same network, such as, for example, your home WiFi network, or the TCD acting as access point. BTTFN does not work over the Internet.

![STAmode-home](img/stamode-home.png)

<p>&nbsp;</p>

![STAmode-car](img/stamode-car.png)

<details>
<summary>More...</summary>
  
>The term "WiFi network" is used for both "WiFi network" and "ip subnet" here for simplicity reasons. However, for BTTFN communication, the devices must be on the same IP subnet, regardless of how they take part in it: They can be connected to different WiFi networks, if those WiFi networks are part of the same ip subnet.

</details>

To connect your SID to the TCD, just enter the TCD's hostname - usually "timecircuits" - in the **_Hostname of TCD_** field in the SID's Web Portal. On the TCD, no special configuration is required. 

Afterwards, the SID and the TCD can communicate wirelessly and 
- play time travel sequences in sync,
- both play an alarm-sequence when the TCD's alarm occurs,
- the SID can be remote controlled through the TCD's keypad (command codes ```6xxx```),
- the SID can remote control the TCD's keypad (see [below](#remote-controlling-the-tcds-keypad))
- the SID queries the TCD for speed (GPS, rotary encoder, Remote), if desired, to adapt its idle pattern to speed,
- the SID queries the TCD for fake power and night mode, in order to react accordingly if so configured,
- pressing ```0``` on the IR remote control or the SID's Time Travel button triggers a synchronized Time Travel on all BTTFN-connected devices, just like if that Time Travel was triggered through the TCD.

#### Remote controlling the TCD's keypad

The SID can, through its IR remote control, remote control the TCD keypad. The TCD will react to pressing a key on the IR remote as if that key was pressed on the TCD keypad.

As a prerequisite, the TCD must be set to permit remote control. This is done on the TCD through keypad command ```995```.

To start TCD keypad remote control, type ```*96ok``` on the SID's IR remote control or issue keypad command ```6096``` on the TCD.

Keys ```0```-```9``` as well as ```ok``` (= ```ENTER``` on the TCD) on your IR remote control will now be registered by the TCD as key presses.

"Holding" a key on the TCD keypad is emulated by pressing ```*``` followed by the key, for instance ```*1``` to toggle the TCD alarm. ```*ok``` (= holding ```ENTER```) is only accepted by the TCD to stop the alarm, but not for entering the keypad menu.

Pressing ```#``` quits TCD keypad remote control mode, as does issuing command ```6097``` on the TCD or through HA/MQTT.

>Since the TCD itself can remote control every other compatible prop (3xxx = Flux Capacitor, 6xxx = SID, 7xxx = Futaba Remote Control, 8xxx = VSR, 9xxx = Dash Gauges), and the IR remote can emulate the TCD keypad, it can essentially remote control every other prop.

### Connecting a TCD by wire

>A wired connection only allows for synchronized time travel sequences, no other communication takes place. A wireless connection over BTTFN/WiFi is much more powerful and therefore recommended over a wired connection.

For a connection by wire, connect GND and GPIO on the SID's "Time Travel" connector to the TCD like in the table below:

<table>
    <tr>
     <td align="center">SID</td>
     <td align="center">TCD with control board >=1.3</td>
     <td align="center">TCD with control board 1.2</td>
    </tr>
   <tr>
     <td align="center">GND of 3-pin connector</td>
     <td align="center">GND of "Time Travel" connector</td>
     <td align="center">GND of "IO14" connector</td>
    </tr>
    <tr>
     <td align="center">TT of 3-pin connector</td>     
     <td align="center">TT OUT of "Time Travel" connector</td>
     <td align="center">IO14 of "IO14" connector</td>
    </tr>
</table>

_Do not connect 3_3V to the TCD!_

Next, head to the Web Portal and set the option **_TCD connected by wire_**. On the TCD, the option [TT-OUT] _"signals Time Travel"_ must be checked.

<details>
<summary>More...</summary>

>You can connect both the TCD and a button to the TT connector. But the button should not be pressed when the option **_TCD connected by wire_** is set, as it might yield unwanted results. Also, note that the button connects IO13 to 3_3V (not GND!).

</details>

## Home Assistant / MQTT

By means of MQTT, your SID can
- display messages on a configured topic on its display, and
- be remote controlled through commands sent to **bttf/sid/cmd**.

The SID supports MQTT protocol versions 3.1.1 and 5.0.

### Display messages

Your SID can subscribe to a user-configured topic and display short messages received for this topic on its display. This can be used to display the status of other HA/MQTT devices, for instance alarm systems. 

Only characters a-z/A-Z/0-9 are supported, the maximum length is - given the nature of the display - eight characters.

### Control the SID via MQTT

The SID can be controlled through messages sent to topic **bttf/sid/cmd**. Supported commands are
- ```TIMETRAVEL```: Start a [time travel](#time-travel)
- ```IDLE```: Switch to idle mode
- ```SA```: Start spectrum analyzer
- ```IDLE_0```, ```IDLE_1```, ```IDLE_2```, ```IDLE_3```, ```IDLE_4```: Select idle pattern
- ```INJECT_x```: See immediately below.

#### The INJECT_x command

This command allows remote control of your SID through HA/MQTT in the same way as through the TCD keypad by injecting commands in the SID's command queue (hence the name). Commands are listed [here](#special_key_sequences); nearly all are supported. For example:

To set idle pattern #4 (```6014```), issue the following command: ```INJECT_6014```

To start the Spectrum Analyzer (```6021```), issue ```INJECT_6021```

To set the brightness level to 15 (```6415```), issue ```INJECT_6415```

### Setup

MQTT requires a "broker" such as [mosquitto](https://mosquitto.org/), [Cassandana](https://github.com/mtsoleimani/cassandana), [RabbitMQ](https://www.rabbitmq.com/), [Ejjaberd](https://www.ejabberd.im/), [HiveMQ](https://www.hivemq.com/) or [EMQX](https://www.emqx.com/), to name a few. For proper operation with low latency, running the broker on your local network is recommended.

![STAmode-mqtt](img/stamode-mqtt.png)

The broker's address needs to be configured in the Web Portal. It can be specified by either domain or IP (IP preferred). The default port is 1883. If a different port is to be used, append a ":" followed by the port number to the domain/IP, such as "192.168.1.5:1884". 

If your broker supports protocol version 3.1.1, stick with 3.1.1. Version 5.0 has no advantages, but more overhead.

If your broker does not allow anonymous logins, a username and password can be specified.

Limitations: TLS/SSL not supported; ".local" domains (MDNS, Bonjour) not supported; the machine running the broker must respond to PING (ICMP) echo requests. MQTT is disabled when your SID is operated in AP-mode or when connected to the TCD run in AP-Mode (TCD-AP).

## Car Setup

If your SID, along with a [Time Circuits Display](https://tcd.out-a-ti.me/), is mounted in a car or other places without a local WiFi network, the following network configuration is recommended:

![STAmode-car](img/stamode-car2.png)

This configuration can easily be achieved by putting both the TCD and the SID in *Car Mode*:

#### TCD

- Set **_Power save timer_** to 0 (zero) in the "AP-mode settings" section on the *WiFi Configuration* page
- Put your TCD in [*Car Mode*](https://tcd.out-a-ti.me/#car-mode) by issuing keypad command ```991```.

#### SID

One-time configuration steps:
- Enter the Web Portal on the SID, click on *Settings* and check that the hostname of the TCD (usually "timecircuits") is present in the  **_Hostname of TCD_** under *Wireless communication (BTTF-Network)* settings.
- Furthermore, on the *WiFi Configuration* page, check that the TCD's WiFi network name (SSID; usually "TCD-AP") and password (if the TCD is configured with a password) are present under *Car mode settings*.

If everything is in place, you can enable Car mode on the SID by typing ```*991ok``` on the remote. The SID will reboot and attempt to connect to the TCD's AP.

You can switch between your "normal" (home, iPhone, ..) WiFi connection and Car mode by entering ```*990ok``` or ```*991ok```, respectively.

To access the SID's Web Portal in Car mode, connect your handheld or computer to the TCD's WiFi network ("TCD-AP"), and direct your browser to http://sid.local.

  ><details><summary>If that fails...</summary>
  >If connecting to http://sid.local fails due to a name resolution error, go to the TCD's keypad menu, navigate to "BTTFN CLIENTS", and look for the SID's IP address there; then direct your browser to that IP by using the URL http://a.b.c.d (a-d being the IP address displayed on the TCD display)</details>

## WiFi Power Saving Features

The Web Portal offers an option for WiFi power saving for AP-mode (ie when the device acts as an access point). This option configures a timer after whose expiration WiFi is switched off; the device is no longer transmitting or receiving data over WiFi.

The timer can be set to 0 (which disables it; WiFi is never switched off; this is the default) or 10-99 minutes. 

After WiFi has been switched off due to timer expiration, it can be re-enabled by entering ```*77ok```, in which case the timers are restarted (ie WiFi is again switched off after timer expiration).

> This command is also used to trigger a re-connection attempt in case your configured WiFi network was not available when the SID was trying to connect, see [here](#home-setup-with-a-pre-existing-local-wifi-network).

## Firmware Installation / Firmware Update

The firmware update process consists of uploading a file through the Web Portal.

First, download the firmware file. It is contained in every [Release package](https://github.com/realA10001986/SID/releases/latest) as an "Asset" and named 
- "**sid-Vx.xx.bin**" for A10001986 releases, 
- "**SID_vX.YY.bin**" for CircuitSetup releases.

> [!TIP]
> If you want to update several props at a time, you can download all current firmwares from one place: https://all.out-a-ti.me

To update the firmware of your SID
- enter the [Web Portal](#the-web-portal),
- click on "Update",
- select the downloaded firmware file in the file selector, and
- click on *Update*.

<!--
<details>
<summary>Firmware update without WiFi</summary>
You can also update the firmware of your SID without using WiFi, by means of an SD card. <i>Your SID must be running firmware 2.01 or later for this procedure.</i>
- Copy the firmware file to the SD card and rename it to __sidfw.bin__,
- put the card in the slot and power up.
</details>
-->

<details>
<summary>Installing on a fresh ESP32...</summary>
If you are using a fresh ESP32, please go <a href="https://install.out-a-ti.me">here</a> and follow the instructions, or - if you are a nerd and want to deal with source code, compilers'n'stuff - see <a href="https://github.com/realA10001986/SID/blob/master/sid/sid.ino">sid.ino</a> for detailed build and upload information.
</details>

## Factory Reset

To reset your SID to factory default settings, issue command sequence ```*697159ok``` twice in a row. 

Since any configured WiFi connection is deleted as well, the SID will reboot in AP-mode.

---

## Appendix A: The Web Portal

### Main page
<!--
##### &#9193; Dash Board

This enters the [Dash Board](#the-dash-board).
-->

##### &#9193; WiFi Configuration

This leads to the [WiFi configuration page](#wifi-configuration)

##### &#9193; Settings

This leads to the [Settings page](#settings).

##### &#9193; HA/MQTT Settings

This leads to the [HomeAssistant/MQTT Settings page](#hamqtt-settings).

##### &#9193; Update

This leads to the firmware update page.

See [here](#firmware-installation--firmware-update) for firmware update instructions.

---

### WiFi Configuration

Through this page you can either connect your SID to your local WiFi network or configure AP mode. 

#### <ins>Connecting to an existing WiFi network</ins>

To connect your SID to your WiFi network, all you need to do is either to click on one of the networks listed at the top or to enter a __Network name (SSID)__, and optionally a __password__ (WPAx). If there is no list displayed, click on "Scan for Networks".

If there are several APs with identical SSID nearby, the SID will connect to the first one it finds, which might not be the one with the strongest signal. It is therefore recommended to select the nearest/strongest AP by its BSSID (AP's MAC address, a unique identifier for a specific AP). You can either manually find out your AP's BSSID and enter it or have it filled out automatically: Click "Scan for Networks", then "Show all APs". If you click on an AP, its BSSID will be copied into BSSID field in the form below. To see which AP is which, hover over the name to see its BSSID as a tooltip.

##### &#9193; Forget Saved WiFi Network

Checking this box (and clicking SAVE) deletes the currently saved WiFi network (SSID and password as well as static IP data) and reboots the device; it will restart in "access point" (AP) mode. See [here](#connecting-to-a-wifi-network).

##### &#9193; Static IP

By default, the SID requests an IP address via DHCP. However, you can also configure a static IP for the SID by entering the IP, netmask, gateway and DNS server. All four fields must be filled for a valid static IP configuration. If you want to stick to DHCP, leave those four fields empty. 

##### &#9193; WiFi connection attempts

Number of times the firmware tries to reconnect to a WiFi network, before falling back to AP-mode. See [here](#connecting-to-a-wifi-network)

##### &#9193; Hostname

The device's hostname in the WiFi network. Defaults to 'sid'. This also is the domain name at which the Web Portal is accessible from a browser in the same local network. The URL of the Web Portal then is http://<i>hostname</i>.local (the default is http://sid.local)

If you have more than one SID in your local network, please give them unique hostnames.

_This setting applies to both AP-mode and when your SID is connected to a WiFi network._ 

##### &#9193; Car mode settings

In Car mode, the device connects to the TCD-AP as configured here instead of the WiFi network configured above. 

Enter your TCD's network name (usually "TCD-AP") in **_Network name (SSID) of TCD-AP_** and the TCD's AP password (if configured on the TCD) in **_Password for TCD-AP_**. 

The **_TCD-AP BSSID_** field is optional for you to fill out. The TCD displays its BSSID (unique access point identifier) on its *WiFi Configuration* page, so you could copy it into this field on your SID. If the _TCD-AP BSSID_ field is left empty, it will be filled out automatically upon the first successful connection to your TCD in Car Mode. This pairs your SID to your TCD and avoids connecting to other people's TCDs at meet-ups with other cars nearby.
> If you ever need to connect your SID to a different TCD (or, for instance, swap out your TCD's circuit board), this field needs to be cleared in order to pair your SID to the new TCD. Note that if the SID fails to connect to a BSSID-identified TCD, it will boot into [AP-Mode](#connecting-to-a-wifi-network) ("SID-AP").

If you want to enter Car mode immediately after saving your settings, check **_Enable car mode now_**. You can also later enable Car mode by typing ```*991ok``` on the remote. ```*990ok``` disables Car mode.

#### <ins>Settings for AP-mode</ins>

##### &#9193; Network name (SSID) appendix

By default, when your SID creates a WiFi network of its own ("AP-mode"), this network is named "SID-AP". In case you have multiple SIDs in your vicinity, you can have a string appended to create a unique network name. If you, for instance, enter "-ABC" here, the WiFi network name will be "SID-AP-ABC". Characters A-Z, a-z, 0-9 and - are allowed.

##### &#9193; Password

By default, and if this field is empty, the SID's own WiFi network ("SID-AP") will be unprotected. If you want to protect your SID access point, enter your password here. It needs to be 8 characters in length and only characters A-Z, a-z, 0-9 and - are allowed.

If you forget this password and are thereby locked out of your SID, enter ```*123456ok``` on the IR remote control; this deletes the WiFi password and reboots. Afterwards, the SID-AP access point will be unprotected.

##### &#9193; WiFi channel

Here you can select one out of 11 channels or have the SID choose a random channel for you. The default channel is 1. Preferred are channels 1, 6 and 11.

WiFI channel selection is key for a trouble-free operation. Disturbed WiFi communication can lead to disrupted sequences, packet loss, hanging or freezing props, and other problems. A good article on WiFi channel selection is [here](https://community.ui.com/questions/Choosing-the-right-Wifi-Channel-on-2-4Ghz-Why-Conventional-Wisdom-is-Wrong/ea2ffae0-8028-45fb-8fbf-60569c6d026d).

If a WiFi Scan was done (which can be triggered by clicking "Scan for Networks"), 

- a list of networks is displayed at the top of the page; click "Show All APs" to list all APs including their channel;
- a "proposed channel" is displayed near the "WiFi channel" drop-down, based on a rather simple heuristic. The banner is green when a channel is excellent, grey when it is impeded by overlapping channels, and when that banner is red operation in AP mode is not recommended due to channels all being used.

The channel proposition is based on all WiFi networks found; it does not take non-WiFi equipment (baby monitors, cordless phones, Bluetooth devices, microwave ovens, etc) into account.

##### &#9193; Power save timer

See [here](#wifi-power-saving-features).

---

### Settings

#### <ins>Basic settings</ins>

##### &#9193; Adhere strictly to movie patterns

If this option is checked, [idle patterns](#basic-operation) 0 through 3 (with or without adaption to TCD-provided speed) will only consist of patterns extracted from the movies (plus some interpolations). If this option is unchecked, random variations will be shown, which is less accurate, but also less monotonous. Purists will want this option to be set, which is also the default. This option can also be changed by typing ```*60ok``` on the IR remote control.

This option setting, along with the current idle pattern number, is only saved if there is an SD card present. Without an SD card, this setting is always reset to "checked" upon power-up.

##### &#9193; Skip time tunnel animation

When set, the time travel sequence will not be animated (no flicker, no "moving bar"). Purists will want this option to be set; the default is unset.

##### &#9193; Show peaks in Spectrum Analyzer

This selects the boot-up setting for showing or not showing the peaks in the Spectrum Analyzer. Can be changed anytime by typing ```*61ok``` on the IR remote control.

##### &#9193; Mirrored Spectrum Analyzer

This enables an alternative flavor of the Spectrum Analyzer: The bars are mirrored around a center axis. This flavor can also be toggled by typing ```*64ok``` on the IR remote control.

##### &#9193; Show positive IR feedback on display

If this option is checked, your SID will show a signal on its display upon a successful command sequence. 

This setting can also be toggled by ```*62ok```. This option has no impact on the small IR feedback LED at the bottom of the SID.

See [here](#appendix-b-led-signals) for all supported signals.

##### &#9193; Show IR command entry feedback on display

If this option is checked, your SID will, upon pressing ```*``` on the IR remote control, show command sequence entry progress by lighting up another red LED on each key pressed. This setting can also be toggled by ```*63ok```.

##### &#9193; Screen saver timer

Enter the number of minutes until the Screen Saver should become active when the SID is idle.

The Screen Saver, when active, disables all LEDs, until 
- a key on the IR remote control is pressed; if IR is [locked](#locking-ir-control), only the ```#``` key deactivates the Screen Saver;
- the time travel button is briefly pressed (the first press when the screen saver is active will not trigger a time travel),
- on a connected TCD, a destination date is entered (only if TCD is wirelessly connected) or a time travel event is triggered (also when wired).

#### <ins>Settings for BTTFN communication</ins>

##### &#9193; Hostname of TCD

If you want to have your SID to communicate with a Time Circuits Display wirelessly ("BTTF-Network"), enter the TCD's hostname - usually 'timecircuits' - here. Although specifying the TCD's IP address is supported as well, the hostname is preferred because it makes your setup independent of the network environment.

##### &#9193; Adapt patterns 0-3 to TCD-provided speed

If this option is checked and your TCD is equipped with a GPS receiver or a rotary encoder, or a [Futaba Remote](https://remote.out-a-ti.me) is present, the SID will adapt its [idle patterns](#basic-operation) 0 through 3 to current speed as transmitted by the TCD.

##### &#9193; Follow TCD fake power

If this option is checked, and your TCD is equipped with a fake power switch, the SID will also fake-power up/down. If fake power is off, no LED is active and the SID will ignore all input from buttons and the IR control.

##### &#9193; Follow TCD night-mode

If this option is checked, and your TCD goes into night mode, the SID will activate the Screen Saver with a very short timeout. 

##### &#9193; '0' and button trigger BTTFN-wide Time Travel

<!-- remove-->If the SID is connected to a TCD through BTTFN, this option allows to trigger a synchronized time travel on all BTTFN-connected devices when pressing ```0``` on the IR remote control or pressing the external Time Travel button, just as if the Time Travel was triggered by the TCD. If this option is unchecked, pressing ```0``` or the Time Travel button only triggers a Time Travel sequence on the SID.

##### &#9193; Show clock when Screen Saver is active

If this option is checked, the SID will show current local time - as queried from the TCD - when the Screen Saver is active.

##### &#9193; Clock off in Night Mode

This option selects whether the clock should be switched off in night mode, or not.

#### <ins>Settings for wired connections</ins>

##### &#9193; TCD connected by wire

Check this if you have a Time Circuits Display connected to the SID by wire. Note that a wired connection only allows for synchronized time travel sequences, no other communication takes place.

While you can connect both a button and the TCD to the "time travel" connector on the SID, the button should not be pressed when this option is set, as it might yield unwanted effects.

Do NOT check this option if your TCD is connected wirelessly (BTTFN, MQTT).

##### &#9193; TCD signals Time Travel without 5s lead

Usually, the TCD signals a time travel with a 5 second lead, in order to give a prop a chance to play an acceleration sequence before the actual time travel takes place. Since this 5 second lead is unique to CircuitSetup props, and people sometimes want to connect third party props to the TCD, the TCD has the option of skipping this 5 second lead. If that is the case, and your SID is connected by wire, you need to set this option.

If your SID is connected wirelessly, this option has no effect.

#### <ins>Other settings</ins>

##### &#9193; Save secondary settings on SD

_Please leave this option checked. It is safe to have this option checked even with no SD card present._

If this is checked, some settings are stored on the SD card. This helps to minimize write operations to the internal flash memory and to prolong the lifetime of your SID. Apart from Flash Wear, there is another reason for using an SD card for settings: The SID needs to save data from time to time. Writing data to internal flash memory can cause delays of up to 1.5 seconds, which might have undesired effects.

If you want copy settings from one SD card to another, do as follows:
- With the old SD card still in the slot, enter the Web Portal, turn off _Save secondary settings on SD_, and click "SAVE".
- After the SID has rebooted, power it down, and swap the SD card for your new one.
- Power-up the SID, enter the Web Portal, re-enable _Save secondary settings on SD_, and click "SAVE".

#### <ins>Hardware configuration settings</ins>

##### &#9193; Disable supplied IR remote control

Check this to disable the supplied remote control; the SID will only accept commands from a learned IR remote (if applicable). 

Note that this only disables the supplied remote, unlike [IR locking](#locking-ir-control), where IR commands from any known remote are ignored.

---

### HA/MQTT Settings

##### &#9193; Home Assistant support (MQTT)

If checked, the SID will connect to the broker (if configured) and send and receive messages via [MQTT](#home-assistant--mqtt)

##### &#9193; Broker IP[:port] or domain[:port]

The broker server address. Can be a domain (eg. "myhome.me") or an IP address (eg "192.168.1.5"). The default port is 1883. If a different port is to be used, it can be specified after the domain/IP and a colon ":", for example: "192.168.1.5:1884". Specifying the IP address is preferred over a domain since the DNS call adds to the network overhead. ".local" (MDNS) domains are not supported.

##### &#9193; Protocol version

The firmware supports MQTT 3.1.1 and 5.0. There is no difference in features, so there is no advantage in selecting 5.0. This was implemented only for brokers that do not support 3.1.1.

##### &#9193; User[:Password]

The username (and optionally the password) to be used when connecting to the broker. Can be left empty if the broker accepts anonymous logins.

##### &#9193; Topic to display

An optional MQTT topic the SID subscribes to in order to display messages on its display. Only eight characters are shown, and only a-z/A-Z and 0-9.

## Appendix B: LED signals

Signals are shown in the top two rows of the display.

<table>
    <tr>
     <td align="left"><img src="img/s_pir.png" width=200></td>
     <td align="left">IR command sequence execution successful</td>
    </tr>
    <tr>
     <td align="left"><img src="img/s_bir.png" width=200></td>
     <td align="left">Bad/unsuccessful command sequence</td>
    </tr>
    <tr>
     <td align="left"><img src="img/s_kprs.png" width=200></td>
     <td align="left"><a href='#remote-controlling-the-tcds-keypad'>TCD-keypad remote control mode</a> started</td>
    </tr>
    <tr>
     <td align="left"><img src="img/s_kpre.png" width=200></td>
     <td align="left"><a href='#remote-controlling-the-tcds-keypad'>TCD-keypad remote control mode</a> ended</td>
    </tr>
    <tr>
     <td align="left"><img src="img/s_upd.png" width=200></td>
     <td align="left">Firmware update available. Shown briefly at power-up.</td>
    </tr>
</table>

---
_Text & images: (C) Thomas Winischhofer ("A10001986"). See LICENSE._ [Source](https://sid.out-a%2dti.me)  
_No generative AI or automated code-completion tools were used in the development of this project._   
_Other props: [Time Circuits Display](https://tcd.out-a%2dti.me) ... [Flux Capacitor](https://fc.out-a%2dti.me) ... [Dash Gauges](https://dg.out-a%2dti.me) ... [VSR](https://vsr.out-a%2dti.me) ... [Remote Control](https://remote.out-a%2dti.me) ... [TFC](https://tfc.out-a%2dti.me) ... [Jukebox](https://jb.out-a%2dti.me)_
