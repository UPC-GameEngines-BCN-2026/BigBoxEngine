# BigBoxEngine

BigBoxEngine is a C++ built game engine using SDL3, ImGui, ImGuizmo, OpenGL, glm, nlohmann json parser, assimp and DevIL. The game is developed by a team of students at UPC-CITM:
    
    - Biel Cadenas Benedicto,
    - José Tur de Zarandieta,
    - Alba Fernández Hernández.

GitHub page of the project: https://github.com/UPC-GameEngines-BCN-2026/BigBoxEngine

When the engine starts, the "Street Environment" scene (Assets/Resources/Street/Street environment_V01.FBX) is loaded automatically, together with a default Camera GameObject.

## Windows

    - Configuration
    - Console
    - Hierarchy
    - Inspector
    - Screen
    - Game
    - Assets
    - Resources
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

In the Hierarchy window the user can see, select, create, reorganise and/or delete gameObjects.

    - To select, simply left-click on the gameObject. Left-clicking on an empty space deselects it.
    - To create, right-click on an empty space of the window. A pop-up will appear with two buttons:
        - "Create Empty": creates an empty gameObject at the root of the scene.
        - "Create Empty Child": creates an empty gameObject as a child of the selected one (only available if there is one selected).
    The user can also right-click on a gameObject and use "Create Empty Child" to create a child of that gameObject. The new 
    gameObject is selected automatically. Empty gameObjects are named "GameObject", "GameObject 1", "GameObject 2"... and a new child
    is placed at the origin of its parent.
    - To delete, right-click on the gameObject. A pop-up will appear with a "Delete" button. The user can also left-click the
    gameObject and use the Delete key.
    - To reorganise, left-click the intended gameObject and drag to its target position. The target can be another gameObject,
    which will make the former a child of the latter. Dropping it on the empty space below the list makes it a root object again.
        - Deleting the parent will delete the child.
        - Deleting the child will not delete the parent.
        - A gameObject cannot be made a child of one of its own children.
    - Select a GameObject before dropping  texture.


### Inspector

In the Inspector window, the user can modify the transform components of any selected gameObject (be it an individual, child, or parent gameObject). 

        - Transforming the parent (from either the Inspector window or the Screen window) will transform the child proportionate to the
        parent. The parent will be transformed relative to the whole scene, while the child will be transformed relative to the parent.
        - Transforming the child will not transform the parent.
        - The "Reset Transform" button sets the gameObject back to position(0,0,0), rotation(0,0,0), scale(1,1,1).

To load a model, drag any fbx from any folder and drop them on the engine window. When a loaded model is selected:
    - Mesh: Shows mesh name, number of vértices and triangles, uvs and vertex colors.
        - References: how many users the mesh has right now (see Resources).
        - Vertex normals: draws the normal of every vertex.
        - Face normals: draws the normal of every triangle from its center.
    - Material:
        - Color
        - Use checkers texture (instead of the albedo)
        - Min filter: Nearest , linear or one of the 4 mipmap filters.
        - Nearest mag filter: switches magnification between linear and nearest.
        - A preview of the albedo texture, with its path, size and number of references.

The Camera is a component too. Any gameObject can get one with the "Add Camera Component" button, and it can be removed with the "X" of its header. When a gameObject has a Camera component, the user can modify:
    - Field of view (vertical, in degrees)
    - Near plane
    - Far plane

    The camera looks down the local -Z axis of its gameObject, so to move or rotate it the user just has to modify its Transform
    (from the Inspector or with the gizmo in the Screen window).

### Screen

The Screen window is where the user sees and manipulates the scene. The main focus is the "seeing" of the scene, which is where the gameObjects render. The user can click some buttons on the top-bar of the screen window:

    - Navigate (shrotcut M): only allows the user to navigate the camera, cannot select any gameObject in the scene nor modify transform values directly in the scene (to modify them, the Inspector window will allow to do it from there).
    
The camera movement is quite simple and works depending on the scene, not on the view:

    - WASD to move forward/backward or to the sides.
    
    - E and Q to control vertical movement.
    
    - Right click and hold on the Screen Window to rotate. While holding it, WASD moves the camera FPS-style. Hold Shift to move twice as fast.
    
    - Alt + Left Click to orbit.
    
    - Zoom in and out with the mouse wheel.

    - F to focus the camera on the selected gameObject.
    

With the following buttons, the user can select a gameObject directly from the scene without needing to use the Hierarchy window. This was done by creating a raycast that should fall inside a bounding Aabb box to select the gameObject. The user can also freely move the camera.
    - Translate (shortcut T): the user can move the selected gameObject using an ImGuizmo. The user may modify only one or any combination of x,y,z axis coordinates simultaneously.
    - Rotate (shortcut R): the user can rotate the selected gameObject using an ImGuizmo. The user may only modify one or all axis simultaneously.
    - Scale (shortcut K): the user can scale the selected gameObject using an ImGuizmo. The user may modify only one axis simultaneously.
    - Hold Ctrl while using the gizmo to snap (0.5 units when translating, 15 degrees when rotating, 0.1 when scaling).

Mouse picking: left-clicking on the scene casts a ray from the camera through the mouse position. The octree gives the gameObjects whose AABB is hit by the ray, and then each of them is tested exactly in its own local space, so the closest one is selected. Clicking on empty space deselects.

The "Culling / Debug" button opens a pop-up with these options:

    - Frustum culling: gameObjects whose AABB is outside the camera frustum are not drawn.
    - Use octree: the frustum culling and the mouse picking use the octree instead of checking every gameObject.
    - Cull scene view with game camera: the Screen window is culled with the game camera's frustum instead of its own, so the user can 
    see from outside which objects the game camera is discarding.
    - Draw bounding boxes: draws the AABB of every gameObject. Green ones are inside the frustum, red ones are culled.
    - Draw game camera frustum: draws the frustum of the game camera in yellow.
    - Draw octree: draws the nodes of the octree in blue.

Next to the button, the counter "Drawn: X / Y" shows how many gameObjects are being drawn out of the total.

### Game

The Game window renders the scene from the point of view of the Camera component (the first gameObject in the scene with one). It uses frustum culling and the octree the same way the Screen window does. If there is no camera in the scene, the window tells the user to add one from File > Add > Camera.

### Assets

The Assets window shows all the files inside the Assets folder. It has two columns:

    - Left: a folder tree of the whole Assets folder.
    - Right: the content of the current folder. Folders are shown as [Folder], and files as [Texture], [Model], [Code] or [File].
        - Click a folder to open it. The "Back" button and the navigation bar on top (Assets > folder > ...) let the user go back.

When a file is selected, the user can:

    - Delete it with the "Delete Asset" button (a pop-up asks for confirmation). Its .meta file and its entry in /Library are deleted too.
    - Delete the current folder with "Delete Current Folder". The same folder inside /Library is deleted as well.
    - Change its import settings, saved in a .meta file next to the asset by clicking "Save Import Settings":
        - Textures: Min filter, Mag filter, Wrapping (Repeat, Clamp to Edge, Mirrored Repeat), Flip X and Flip Y, and the source
        (Assets original or Library imported).
        - Models: Global scale, Axis (Y Up or Z Up), Ignore Cameras, Ignore Lights, and the source (Assets original or Library imported).
    - Import a model into the scene with the "Import Model" button, using the import settings shown.

### Resources

The Resources window shows every mesh and texture that is loaded in memory right now, so the user can see the reference counting working. It has two lists, Meshes and Textures, each with the number of loaded resources and a table with:

    - Name: the name of the mesh or texture.
    - References: how many users the resource has. For example, if three gameObjects use the same texture, it is loaded only once
    and the window shows it with 3 references.
    - Path: the file in /Library the resource was loaded from (hover it to see the full path).

When no gameObject uses a resource anymore (for example, after deleting them), it is freed and disappears from the list.

### Header Menu

The Header Menu is not a window per se, but it contains buttons that lead to other, real, windows or lets interact with them. The buttons in the Header Menu are:

    - File: 
        - "Save Scene" (shortcut Ctrl + S) and "Load Scene" (shortcut Ctrl + O): explained in Scene Serialization.
        - "Add": takes to other buttons: "New Primitive Object", which allows adding default Sphere, Cube, Cylinder and/or Pyramid;
        "Create Empty" and "Create Empty Child", which work the same as in the Hierarchy; "Camera", which adds a new gameObject with a
        Camera component; and "Import Model" (shortcut Ctrl + I), which allows as of now only to import .fbx files that spawn at
        position(0,0,0), rotation(0,0,0), scale(1,1,1).
        - "Exit" (shortcut Alt + F4).
    - View: this buttons lets the user toggle which windows (all which were previously explored) are active. The configuration starts 
    closed, while the rest are on default open. "Show all" and "Hide all" open or close all of them at once.
    - Help: includes buttons that link to the GitHub documentation, Report a bug and Download latest release. The "About" button opens a window with the specificactions of the project, members and organization.
    - Start / Pause / Stop: explained in Simulation.

## Simulation (Start / Pause / Stop)

In the middle of the Header Menu there are three buttons that control the simulation:

    - Start: saves the current state of the scene and starts the simulation. The time running is shown in green next to the buttons.
    - Pause: pauses the simulation. The time is shown in yellow, and the Start button becomes "Resume".
    - Stop: stops the simulation and the scene goes back to the state it had when Start was pressed. Any change made while playing 
    (moving, deleting or creating gameObjects...) is undone. The selected gameObject stays selected.

Scenes cannot be saved or loaded while the simulation is playing or paused.

## Scene Serialization

The whole scene can be saved to a .scene file (a JSON file) and loaded back:

    - Save Scene (Ctrl + S): opens a dialog to choose where to save it. If the name has no .scene extension, it is added.
    - Load Scene (Ctrl + O): opens a dialog to choose a .scene file. A pop-up asks for confirmation, since the current scene will be discarded.

The file stores the editor camera, and for every gameObject its name, UID, parent UID, transform, primitive type, mesh, material and camera component. When loading, the hierarchy is rebuilt using the UIDs.

## Library (Custom File Format)

On start, the engine creates the /Library folder and imports into it every texture inside /Assets. Models are imported the first time they are loaded. After that, the engine reads them from /Library instead of using assimp or DevIL again, so the .fbx files are not needed for running the scene.

    - Library/Model/*.model: a JSON file per model, with its meshes, transforms, materials and textures.
    - Library/Meshes/*.mesh: our own binary format, with the vertices, indices and whether it has normals, uvs and colors.
    - Library/Textures/*.tex: our own binary format, with the size and the pixels of the texture.

Every file in /Library saves the date and size of its source file in /Assets. If the source changes, or a file in /Library is missing, it is generated again from /Assets and its .meta file.

Meshes and textures use reference counting: a mesh or texture is only once in memory, no matter how many gameObjects use it, and it is freed when no gameObject uses it anymore. The number of references can be seen in the Resources window and in the Mesh and Material sections of the Inspector.

## Additional Comments

    - The octree is rebuilt every frame, so gameObjects that move are always in the right node.
    - While playing the simulation, nothing moves on its own yet (there are no scripts). Start / Stop saves and restores the scene, so the user can make changes while playing and see them undone when stopping.
