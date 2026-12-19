# Fractus
Real-time fractal-generating software


## Download:
Download `Fractus.exe` from the latest release on the Releases page and run it; no installation needed. Windows may show a SmartScreen warning because the exe isn't signed; click "More info" then "Run anyway". For linux machines, follow the directions in the build-linux folder.


## How Does it Work:
The program uses C++ with OpenGL rendering. The user is able to create sub-screens that have the same aspect ratio of the user's display. The sub-screens are able to be moved, scaled, and rotated by the user. They have a very low opacity and can be stacked on top of each other. Every frame, the entire screen is captured and pasted on top of each of the sub-screens. Because of this, self-similar fractals can be generated in real time with ease. 


## Controls:
| Control | Function |
| :------- | :------: |
| Middle Click | Create sub-screen |
| Left Click | Select sub-screen(s) + Move sub-screen(s) |
| Right Click | Delete sub-screen(s) |
| Scroll | Scale selected sub-screen(s) |
| A/D | Rotate selected sub-screen(s) |
| W/S | Increase/Decrease alpha of selected sub-screen(s) |
| Space | Enter scaling mode |
| E | Open advanced menu for selected sub-screen(s) |
| B | Spawn a ball at cursor |
| Esc | Exit program |
| Right Shift | Enter windowed mode |

Other functions:
Holding CTRL enables multi select. You can click on multiple screens and control them at the same time, you can also drag out a box selection. Holding CTRL also allows for entering precise values in the menu.


## Menu Guide:

<img width="227" height="456" alt="image" src="https://github.com/user-attachments/assets/71989827-1748-4001-8f98-452880c5cb85" />

When selecting a sub-screen (or multiple), you can use the menu for explore much more.

Alterations:
- Shape is pretty self-explanatory. Examples: Polygon, Ellipse, Star.
- Aim contains functions that describe how pixels are being processed on the screen. Examples: Julia, Möbius, Inversion, and Newton
- Source is just single button that adds the recursive logic to the stack; Every screen starts with one by default and all the aim don't do anything without a source
- Effects contain all the post processing visual effects; these get propagated as well. Examples: Sharpen, Invert, etc.

The Stack:
- You can add as many alterations as you want to the stack
- Most alterations have settings within each one; be sure to mess with them for best results
- Order matters; changing around the order of affecters can produce wildly different results

Screen:
- Rotation and size can be set numerically here for precision
- Proportion is here to manually edit the dimensions by percent and or reset them to scale with the screen

Refresh and Delay:
- Refresh controls how fast the screen will propagate the pixels; Low Hz = choppy, High Hz = snappy
- Delay controls how long to wait between propagation; Low Delay = responsive, High delay = watch the fractal form slowly

Color picker:
- Self explanatory

Global:
- Opens a menu where experimental values relating to hitbox detection can be controlled


## Optimizations
This project was originally made in Python. The major problem was that it was heavily dropping in frame rate whenever hundreds of alpha values were being added (sometimes as bad as 15 fps). Since I loved the idea of this, I badly wanted to improve the effieciency, but I couldn't quite get to the level I wanted in Python. Knowing this, I decided to make a switch to C++ in hopes of great performance. Discovering that C++ can have high and low-level integrations, I decided to opt for somewhere in the middle because I think a lower-level integration could have diminishing returns. I used OpenGL because I knew rendering was the real bottleneck in this project.


## Difficulties:
When I made the switch to C++, I was expecting it to be a smooth process since the actual logic and math is already done. I was wrong. The real problem was that I was 5 weeks away from my first C++ class. I had no idea what I was doing; it wasn't really fun to figure out what was going on while trying to build a program of this calibre. There were times where I was just hoping to build without errors. In hindsight, I probably should have just waited for my class to start. I made so much more progress after I knew what was happening. Another huge challenge was OpenGL's blending system. It really puts all the power in the programmer's hands at the cost of it being finicky and hard to understand. For example, it was surprisingly hard to make the program handle all colors correctly; because of additive blending, adding the same color hundreds of times approaches white instead of the intended color.

## Examples:

### Possible with 1.0.0:
<img width="2560" height="1600" alt="Screenshot (37)" src="https://github.com/user-attachments/assets/a64e8ac0-3beb-4044-87a0-6b38b6aaccad" />

<img width="2560" height="1600" alt="Screenshot (33)" src="https://github.com/user-attachments/assets/b2a3da51-66a7-449d-b500-1cdc2e33e216" />

<img width="2560" height="1600" alt="Screenshot (38)" src="https://github.com/user-attachments/assets/0c98037c-b450-4e27-b5c1-f095e24f1535" />

### Possible with 1.1.0:

<img width="2562" height="1603" alt="Screenshot 2026-09-22 21590" src="https://github.com/user-attachments/assets/22fb72ef-adf4-4289-a6de-73b3c84dc570" />

<img width="1280" height="800" alt="Screenshot 2026-12-13 010222" src="https://github.com/user-attachments/assets/6d65eaeb-64e9-49e5-9b07-e2f392cb842f" />

<img width="2559" height="1439" alt="Screenshot 2026-09-19 001942" src="https://github.com/user-attachments/assets/367fc7a2-b8b9-4711-8368-d701a2a77b44" />

<img width="2559" height="1439" alt="Screenshot 2026-09-27 161122" src="https://github.com/user-attachments/assets/d0b963ab-580b-4afd-b196-80dc4ef8382e" />

<img width="2559" height="1439" alt="Screenshot 2026-09-28 003057" src="https://github.com/user-attachments/assets/2fa47a3e-52ee-45f9-8a0f-9c98916a2688" />

<img width="2559" height="1439" alt="Screenshot 2026-09-30 005508" src="https://github.com/user-attachments/assets/e694ea36-a439-4b5a-afef-5af7a80b3fa7" />

<img width="2559" height="1439" alt="Screenshot 2026-10-07 003241" src="https://github.com/user-attachments/assets/fa442ee5-cdec-450b-977c-c254e02f5238" />

<img width="2559" height="1439" alt="Screenshot 2026-09-17 204318" src="https://github.com/user-attachments/assets/283b0941-369a-4985-bf35-17516f9ec455" />

<img width="2559" height="1439" alt="Screenshot 2026-10-09 204951" src="https://github.com/user-attachments/assets/49f3174e-6434-432b-b884-6e680d25d1b2" />

<img width="2559" height="1439" alt="Screenshot 2026-10-06 020257" src="https://github.com/user-attachments/assets/df84247a-493f-4421-b7ec-66355f8d9804" />



