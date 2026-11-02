# BigBoxEngine


## Windows

    - Configuration
    - Console
    - Hierarchy
    - Inspector
    - Screen
    - Header Menu

### Configuration Window

In the configuration window, there are three subsections: Application, Window, and Hardware. 

In Application, the user can see:
    - the App Name,
    - the Organization it belongs to,
    - a slider for Max FPS that auto-sets to unlimited if it is set to 0, with max 240FPS
    - VSync toggle set to 60FPS
    - Framerate and MS graphs

In Window, the user can see:
    - a slider for Width and another for Height of the whole app window
    - 4 toggles that modify the whole app window (Fullscreen, Resizable, Borderless and Full Desktop)

In Hardware, the user can see their machine's hardware information (CPU, RAM, GPU, VRAM)

### Console Window



### Hierarchy


### Inspector

In the Inspector window the user can see, select or delete gameObject


### Screen

The Screen window is where the user sees and manipulates the scene. The main focus is the "seeing" of the scene, which is where the gameObjects render. The user can click some buttons on the top-bar of the screen window:
    - Navigate (shrotcut M): only allows the user to navigate the camera, cannot select any gameObject in the scene nor modify transform values directly in the scene (to modify them, the Inspector window will allow to do it from there).

With th following buttons, the user can select a gameObject directly from the scene without needing to use the hierarchy. This was done by creating a raycast that should fall inside a bounding Aabb box. 
    - Translate (shortcut T): the user can move the selected gameObject using an ImGuizmo. The user may modify only one or any combination of x,y,z axis coordinates simultaneously.
    - Rotate (shortcut R): the user can rotate the selected gameObject using an ImGuizmo. The user may only modify one or all axis simultaneously.
    - Scale (shortcut K): the user can scale the selected gameObject using an ImGuizmo. The user may modify only one axis simultaneously.


### Header Menu