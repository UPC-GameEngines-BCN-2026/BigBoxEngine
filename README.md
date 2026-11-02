# BigBoxEngine

BigBoxEngine is a C++ built game engine using SDL3, ImGui, OpenGL, nlohmann json parser, assimp and DevIL. The game is developed by a team of students at UPC-CITM:
    
    - Biel Cadenas Benedicto,
    - José Tur de Zarandieta,
    - Alba Fernández Hernández.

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

The Console window is used to log relevant information: from informing of changes in gameObjects, to errors and warnings and engine start-up information.

### Hierarchy

In the Hierarchy window the user can see, select, reorganise and/or delete gameObjects.

    - To select, simply left-click on the gameObject.
    - To delete, right-click on the gameObject. A pop-up will appear with a "Delete" button. The user can also left-click the
    gameObject and use the Delete key.
    - To reorganise, left-click the intended gameObject and drag to its target position. The target can be another gameObject,
    which will make the former a child of the latter. 
        - Deleting the parent will delete the child.
        - Deleting the child will not delete the parent.
    - Select a GameObject before dropping  texture.


### Inspector

In the Inspector window, the user can modify the transform components of any selected gameObject (be it an individual, child, or parent gameObject). 

        - Transforming the parent (from either the Inspector window or the Screen window) will transform the child proportionate to the
        parent. The parent will be transformed relative to the whole scene, while the child will be transformed relative to the parent.
        - Transforming the child will not transform the parent.

To load a model, drag any fbx from any folder and drop them on the engine window. When a loaded model is selected:
    - Mesh: Shows mesh name, number of vértices and triangles, uvs and vertex colors.
        - Vertex normals: draws the normal of every vertex.
        - Face normals: draws the normal of every triangle from its center.
    - Material:
        - Color
        - Use checkers texture (instead of the albedo)
        - Min filter: Nearest , linear or one of the 4 mipmap filters.
        - Nearest mag filter: switches magnification between linear and nearest.

### Screen

The Screen window is where the user sees and manipulates the scene. The main focus is the "seeing" of the scene, which is where the gameObjects render. The user can click some buttons on the top-bar of the screen window:

    - Navigate (shrotcut M): only allows the user to navigate the camera, cannot select any gameObject in the scene nor modify transform values directly in the scene (to modify them, the Inspector window will allow to do it from there).
    
The camera movement is quite simple and works depending on the scene, not on the view:

    - WASD to move forward/backward or to the sides.
    
    - E and Q to control vertical movement.
    
    - Right click and hold on the Screen Window to rotate.
    
    - Alt + Left Click to orbit.
    
    - Zoom in and out with the mouse wheel.
    

With th following buttons, the user can select a gameObject directly from the scene without needing to use the Hierarchy window. This was done by creating a raycast that should fall inside a bounding Aabb box to select the gameObject. The user can also freely move the camera.
    - Translate (shortcut T): the user can move the selected gameObject using an ImGuizmo. The user may modify only one or any combination of x,y,z axis coordinates simultaneously.
    - Rotate (shortcut R): the user can rotate the selected gameObject using an ImGuizmo. The user may only modify one or all axis simultaneously.
    - Scale (shortcut K): the user can scale the selected gameObject using an ImGuizmo. The user may modify only one axis simultaneously.

### Header Menu

The Header Menu is not a window per se, but it contains buttons that lead to other, real, windows or lets interact with them. The buttons in the Header Menu are:

    - File: this button includes the "Exit" button (shortcut Alt + F4) and the "Add" button. The latter takes to two other buttons: 
    "New Primitive Object", which allows adding default Sphere, Cube, Cylinder and/or Pyramid; and "Import Model", which allows as of 
    now only to import .fbx files that spawn at position(0,0,0), rotation(0,0,0), scale(1,1,1). The importable files possible to import 
    using this button is to be updated in future releases.
    - View: this buttons lets the user toggle which windows (all which were previously explored) are active. The configuration starts 
    closed, while the rest are on default open.
    - Help: includes buttons that link to the GitHub documentation, Report a bug and Download latest release. The "About" button opens a window with the specificactions of the project, members and organization.
