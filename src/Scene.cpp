#include "Scene.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Scene::Scene() : nearestObject(nullptr)
{
    // Two point lights for good coverage
    lights[0] = {
        {7.0f, 4.5f, 7.5f},     // position
        {0.2f, 0.2f, 0.22f},    // ambient
        {0.9f, 0.88f, 0.85f},   // diffuse
        {1.0f, 1.0f, 1.0f},     // specular
        1.0f, 0.045f, 0.0075f   // attenuation
    };
    lights[1] = {
        {14.0f, 4.5f, 7.5f},    // position
        {0.15f, 0.15f, 0.17f},  // ambient
        {0.8f, 0.78f, 0.75f},   // diffuse
        {0.9f, 0.9f, 0.9f},     // specular
        1.0f, 0.045f, 0.0075f   // attenuation
    };

    buildRoom();
    buildPosters();
    buildRobotisOP3();
    buildTurtleBot3();
    buildHROS1(glm::vec3(16.0f, 0.0f, 5.0f), "Endo");
    buildHROS1(glm::vec3(4.0f, 0.0f, 11.0f), "Orion");
    buildThormang3();
    buildHusky();
}

void Scene::update(const glm::vec3 &playerPos, float dt)
{
    nearestObject = nullptr;
    float minDist = 999.0f;

    for (auto &obj : objects)
    {
        obj->update(dt);
        float dist = glm::distance(playerPos, obj->getPosition());
        if (dist < obj->getInteractionRadius() && dist < minDist)
        {
            minDist = dist;
            nearestObject = obj.get();
        }
    }
}

void Scene::triggerNearestAnimation()
{
    if (nearestObject)
        nearestObject->toggleAnimation();
}

void Scene::render(Shader &phongShader, const Camera &camera)
{
    phongShader.bind();
    phongShader.setUniformMatrix4fv("u_view", camera.view);
    phongShader.setUniformMatrix4fv("u_projection", camera.projection);
    phongShader.setUniform3f("u_viewPos", camera.getPlayerPos().x, camera.getPlayerPos().y, camera.getPlayerPos().z);

    // Set lights
    phongShader.setUniform3f("lights[0].position", lights[0].position.x, lights[0].position.y, lights[0].position.z);
    phongShader.setUniform3f("lights[0].ambient", lights[0].ambient.r, lights[0].ambient.g, lights[0].ambient.b);
    phongShader.setUniform3f("lights[0].diffuse", lights[0].diffuse.r, lights[0].diffuse.g, lights[0].diffuse.b);
    phongShader.setUniform3f("lights[0].specular", lights[0].specular.r, lights[0].specular.g, lights[0].specular.b);
    phongShader.setUniform1f("lights[0].constant", lights[0].constant);
    phongShader.setUniform1f("lights[0].linear", lights[0].linear);
    phongShader.setUniform1f("lights[0].quadratic", lights[0].quadratic);

    phongShader.setUniform3f("lights[1].position", lights[1].position.x, lights[1].position.y, lights[1].position.z);
    phongShader.setUniform3f("lights[1].ambient", lights[1].ambient.r, lights[1].ambient.g, lights[1].ambient.b);
    phongShader.setUniform3f("lights[1].diffuse", lights[1].diffuse.r, lights[1].diffuse.g, lights[1].diffuse.b);
    phongShader.setUniform3f("lights[1].specular", lights[1].specular.r, lights[1].specular.g, lights[1].specular.b);
    phongShader.setUniform1f("lights[1].constant", lights[1].constant);
    phongShader.setUniform1f("lights[1].linear", lights[1].linear);
    phongShader.setUniform1f("lights[1].quadratic", lights[1].quadratic);

    phongShader.setUniform1i("u_useTexture", 0);

    // Draw room
    room->draw(phongShader);

    // Draw objects
    for (auto &obj : objects)
        obj->draw(phongShader);

}

void Scene::registerColliders(Camera &camera) const
{
    for (const auto &obj : objects)
        camera.addCollider(obj->getPosition(), 1.0f);
}

void Scene::buildRoom()
{
    room = std::make_unique<SceneObject>("Room", "Laboratory Room", glm::vec3(0.0f));
    floorTex = std::make_unique<Texture>("../res/vinyl_floor.png");

    // Floor
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_WIDTH / 2, 0, ROOM_DEPTH / 2));
        // texRepeat=8: tile the vinyl pattern 8x across the room
        room->addPart(Mesh::createPlane(ROOM_WIDTH, ROOM_DEPTH, 8.0f), Material::floor(), t, floorTex->getID());
    }
    // Ceiling
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_WIDTH / 2, ROOM_HEIGHT, ROOM_DEPTH / 2));
        glm::mat4 r = glm::rotate(t, glm::radians(180.0f), glm::vec3(1, 0, 0));
        room->addPart(Mesh::createPlane(ROOM_WIDTH, ROOM_DEPTH, 4.0f), Material::ceiling(), r);
    }
    // Back wall (-Z)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_WIDTH / 2, ROOM_HEIGHT / 2, 0));
        room->addPart(Mesh::createBox(ROOM_WIDTH, ROOM_HEIGHT, 0.15f), Material::wall(), t);
    }
    // Front wall (+Z)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_WIDTH / 2, ROOM_HEIGHT / 2, ROOM_DEPTH));
        room->addPart(Mesh::createBox(ROOM_WIDTH, ROOM_HEIGHT, 0.15f), Material::wall(), t);
    }
    // Left wall (-X)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(0, ROOM_HEIGHT / 2, ROOM_DEPTH / 2));
        room->addPart(Mesh::createBox(0.15f, ROOM_HEIGHT, ROOM_DEPTH), Material::wall(), t);
    }
    // Right wall (+X)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(ROOM_WIDTH, ROOM_HEIGHT / 2, ROOM_DEPTH / 2));
        room->addPart(Mesh::createBox(0.15f, ROOM_HEIGHT, ROOM_DEPTH), Material::wall(), t);
    }

    // Door on front wall — centered at x=10, interior face z≈14.925
    {
        const float DX   = ROOM_WIDTH - 1.8f;  // right corner, clear of posters
        const float DZ   = ROOM_DEPTH - 0.08f; // just inside the front wall
        const float DW   = 1.1f;               // door panel width
        const float DH   = 2.3f;               // door panel height
        const float FT   = 0.12f;              // frame thickness
        const float FD   = 0.14f;              // frame depth (into wall)

        Material panelMat  = {{0.08f,0.08f,0.10f},{0.25f,0.28f,0.35f},{0.9f,0.9f,1.0f}, 96.0f};
        Material frameMat  = {{0.10f,0.10f,0.10f},{0.40f,0.40f,0.40f},{0.6f,0.6f,0.6f}, 32.0f};
        Material handleMat = {{0.12f,0.08f,0.01f},{0.75f,0.58f,0.08f},{1.0f,0.9f,0.5f},128.0f};

        auto T = [](float x, float y, float z) {
            return glm::translate(glm::mat4(1.0f), glm::vec3(x, y, z));
        };

        // Panel
        room->addPart(Mesh::createBox(DW, DH, 0.05f), panelMat,
                      T(DX, DH / 2.0f, DZ - 0.03f));

        // Frame — left post
        room->addPart(Mesh::createBox(FT, DH + FT, FD), frameMat,
                      T(DX - DW/2.0f - FT/2.0f, (DH + FT)/2.0f, DZ));
        // Frame — right post
        room->addPart(Mesh::createBox(FT, DH + FT, FD), frameMat,
                      T(DX + DW/2.0f + FT/2.0f, (DH + FT)/2.0f, DZ));
        // Frame — top bar
        room->addPart(Mesh::createBox(DW + FT*2.0f, FT, FD), frameMat,
                      T(DX, DH + FT/2.0f, DZ));

        // Handle — small box on the right side of the panel
        room->addPart(Mesh::createBox(0.06f, 0.18f, 0.06f), handleMat,
                      T(DX + DW/2.0f - 0.12f, DH * 0.42f, DZ - 0.06f));
        // Handle back plate
        room->addPart(Mesh::createBox(0.04f, 0.26f, 0.03f), handleMat,
                      T(DX + DW/2.0f - 0.12f, DH * 0.42f, DZ - 0.04f));
    }
}


void Scene::buildPosters()
{
    // White material — texture provides the color, Phong handles lighting
    Material posterMat = {{1.0f,1.0f,1.0f}, {1.0f,1.0f,1.0f}, {0.3f,0.3f,0.3f}, 16.0f};

    const float OFF = 0.08f;  // gap from wall surface
    const float CY  = 2.2f;   // vertical centre (eye-level)
    const float PH  = 2.4f;   // fixed height in world units; width is derived from image aspect ratio

    const float FW = ROOM_WIDTH  - OFF;  // right wall x
    const float FZ = ROOM_DEPTH - OFF;  // front wall z

    struct PosterDef { const char *path; glm::vec3 center; float yawDeg; };
    PosterDef defs[] = {
        // Back wall (z=0, face +Z) — 3 posters
        {"../res/image/Optimus Prime.jpeg",    {4.0f,  CY, OFF},    0.0f},
        {"../res/image/Spaceman.jpeg",          {10.0f, CY, OFF},    0.0f},
        {"../res/image/White Gundam Racer.jpeg",{16.0f, CY, OFF},    0.0f},

        // Front wall (z=15, face -Z) — 3 posters
        {"../res/image/\xf0\x9f\x94\xa5 Free download Real Steel Atom Wallpaper By The Dude L on WallpaperSafari.jpeg",
                                               {4.0f,  CY, FZ},   180.0f},
        {"../res/image/Paul Shipper Pacific Rim poster.jpeg",
                                               {10.0f, CY, FZ},   180.0f},
        {"../res/image/the doctor will see you now\xe2\x80\xa6.jpeg",
                                               {16.0f, CY, FZ},   180.0f},

        // Left wall (x=0, face +X) — 2 posters
        {"../res/image/_.jpeg",                {OFF, CY, 4.5f},    90.0f},
        {"../res/image/_ (1).jpeg",            {OFF, CY, 10.5f},   90.0f},

        // Right wall (x=20, face -X) — 2 posters
        {"../res/image/Gipsy Danger - Pacific Rim by tommasorenieri_deviantart.com on @deviantART _ Pacific rim, Pacific rim jaeger, Gipsy danger",
                                               {FW, CY, 5.0f},   -90.0f},
        {"../res/image/Ochobot transparent PNG - StickPNG.jpeg",
                                               {FW, CY, 11.0f},  -90.0f},
    };

    for (auto &d : defs)
    {
        posterTextures.push_back(std::make_unique<Texture>(d.path));
        Texture *tex = posterTextures.back().get();
        GLuint tid = tex->getID();

        // Derive width from real image aspect ratio so the poster is never stretched
        float aspect = (tex->getHeight() > 0)
                       ? (float)tex->getWidth() / (float)tex->getHeight()
                       : 1.0f;
        float pw = PH * aspect;

        glm::mat4 t = glm::translate(glm::mat4(1.0f), d.center);
        if (d.yawDeg != 0.0f)
            t = glm::rotate(t, glm::radians(d.yawDeg), glm::vec3(0.0f,1.0f,0.0f));
        t = glm::rotate(t, glm::radians(90.0f), glm::vec3(1.0f,0.0f,0.0f));

        room->addPart(Mesh::createPlane(pw, PH, 1.0f), posterMat, t, tid);
    }
}

void Scene::buildRobotisOP3()
{
    auto obj = std::make_unique<SceneObject>(
        "ROBOTIS OP3 Humanoid",
        "Robot humanoid bipedal ROBOTIS OP3 (Open Platform).\n"
        "20 DOF: 6/kaki, 3/lengan, 2 kepala.\n"
        "Aktuator: 20x Dynamixel XM430-W350.\n"
        "Sensor: IMU, kamera Logitech C920.\n"
        "Digunakan untuk riset AI, computer vision, & RoboCup.",
        glm::vec3(4.0f, 0.0f, 5.0f), 3.5f);

    const std::string meshPath = "../res/models/op3/meshes/";
    const float s = 0.002f; // 2x real size
    Material robotGrey = {{0.15f, 0.15f, 0.15f}, {0.6f, 0.6f, 0.6f}, {0.8f, 0.8f, 0.8f}, 32.0f};

    // URDF coords are Z-up. Convert joint origin (ux, uy, uz) to OpenGL Y-up: (ux, uz, -uy)
    // The STL loader already does this conversion internally.
    // We accumulate joint offsets along each kinematic chain.
    const float sc = 2.0f;
    auto urdf2gl = [sc](float ux, float uy, float uz) -> glm::vec3 {
        return glm::vec3(ux * sc, uz * sc, -uy * sc);
    };

    float pedH = 0.9f;
    float footToBody = 0.281f * sc;
    float bodyY = pedH + 0.02f + footToBody;

    // Display pedestal
    obj->addPart(Mesh::createBox(0.8f, pedH, 0.8f), Material::concrete(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH / 2, 0)));
    obj->addPart(Mesh::createBox(0.85f, 0.02f, 0.85f), Material::metal(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH + 0.01f, 0)));

    glm::mat4 rotOP3 = glm::rotate(glm::mat4(1.0f), glm::radians(270.0f), glm::vec3(0, 1, 0));

    auto addSTL = [&](const std::string &file, glm::vec3 offset) {
        glm::vec3 bodyPos(0, bodyY, 0);
        glm::mat4 t = glm::translate(glm::mat4(1.0f), bodyPos) * rotOP3 * glm::translate(glm::mat4(1.0f), offset - bodyPos);
        obj->addPart(Mesh::loadSTL(meshPath + file, s), robotGrey, t);
    };

    glm::vec3 bodyPos(0, bodyY, 0);
    addSTL("body.stl", bodyPos);

    // base.stl is the backpack/battery area, also at body origin
    addSTL("base.stl", bodyPos);

    // ===== RIGHT LEG =====
    // r_hip_yaw: parent=body_link, origin xyz="0.0 -0.035 0.0"
    glm::vec3 r_hip_yaw = bodyPos + urdf2gl(0.0f, -0.035f, 0.0f);
    addSTL("rl1.stl", r_hip_yaw);

    // r_hip_roll: parent=r_hip_yaw, origin xyz="-0.024 0.0 -0.0285"
    glm::vec3 r_hip_roll = r_hip_yaw + urdf2gl(-0.024f, 0.0f, -0.0285f);
    addSTL("rl2.stl", r_hip_roll);

    // r_hip_pitch: parent=r_hip_roll, origin xyz="0.0241 -0.019 0.0"
    glm::vec3 r_hip_pitch = r_hip_roll + urdf2gl(0.0241f, -0.019f, 0.0f);
    addSTL("rl3.stl", r_hip_pitch);

    // r_knee: parent=r_hip_pitch, origin xyz="0.0 0.0 -0.11015"
    glm::vec3 r_knee = r_hip_pitch + urdf2gl(0.0f, 0.0f, -0.11015f);
    addSTL("rl4.stl", r_knee);

    // r_ank_pitch: parent=r_knee, origin xyz="0 0 -0.110"
    glm::vec3 r_ank_pitch = r_knee + urdf2gl(0.0f, 0.0f, -0.110f);
    addSTL("rl5.stl", r_ank_pitch);

    // r_ank_roll: parent=r_ank_pitch, origin xyz="-0.0241 0.019 0"
    glm::vec3 r_ank_roll = r_ank_pitch + urdf2gl(-0.0241f, 0.019f, 0.0f);
    addSTL("rl6.stl", r_ank_roll);

    // ===== LEFT LEG =====
    // l_hip_yaw: parent=body_link, origin xyz="0.0 0.035 0.0"
    glm::vec3 l_hip_yaw = bodyPos + urdf2gl(0.0f, 0.035f, 0.0f);
    addSTL("ll1.stl", l_hip_yaw);

    // l_hip_roll: parent=l_hip_yaw, origin xyz="-0.024 0.0 -0.0285"
    glm::vec3 l_hip_roll = l_hip_yaw + urdf2gl(-0.024f, 0.0f, -0.0285f);
    addSTL("ll2.stl", l_hip_roll);

    // l_hip_pitch: parent=l_hip_roll, origin xyz="0.0241 0.019 0.0"
    glm::vec3 l_hip_pitch = l_hip_roll + urdf2gl(0.0241f, 0.019f, 0.0f);
    addSTL("ll3.stl", l_hip_pitch);

    // l_knee: parent=l_hip_pitch, origin xyz="0.0 0.0 -0.11015"
    glm::vec3 l_knee = l_hip_pitch + urdf2gl(0.0f, 0.0f, -0.11015f);
    addSTL("ll4.stl", l_knee);

    // l_ank_pitch: parent=l_knee, origin xyz="0 0 -0.110"
    glm::vec3 l_ank_pitch = l_knee + urdf2gl(0.0f, 0.0f, -0.110f);
    addSTL("ll5.stl", l_ank_pitch);

    // l_ank_roll: parent=l_ank_pitch, origin xyz="-0.0241 -0.019 0"
    glm::vec3 l_ank_roll = l_ank_pitch + urdf2gl(-0.0241f, -0.019f, 0.0f);
    addSTL("ll6.stl", l_ank_roll);

    // ===== RIGHT ARM =====
    // r_sho_pitch: parent=body_link, origin xyz="-0.001 -0.06 0.111"
    glm::vec3 r_sho_pitch = bodyPos + urdf2gl(-0.001f, -0.06f, 0.111f);
    addSTL("ra1.stl", r_sho_pitch);

    // r_sho_roll: parent=r_sho_pitch, origin xyz="0.019 -0.0285 -0.010"
    glm::vec3 r_sho_roll = r_sho_pitch + urdf2gl(0.019f, -0.0285f, -0.010f);
    addSTL("ra2.stl", r_sho_roll);

    // r_el: parent=r_sho_roll, origin xyz="0.0 -0.0904 -0.0001"
    glm::vec3 r_el = r_sho_roll + urdf2gl(0.0f, -0.0904f, -0.0001f);
    addSTL("ra3.stl", r_el);

    // ===== LEFT ARM =====
    // l_sho_pitch: parent=body_link, origin xyz="-0.001 0.06 0.111"
    glm::vec3 l_sho_pitch = bodyPos + urdf2gl(-0.001f, 0.06f, 0.111f);
    addSTL("la1.stl", l_sho_pitch);

    // l_sho_roll: parent=l_sho_pitch, origin xyz="0.019 0.0285 -0.010"
    glm::vec3 l_sho_roll = l_sho_pitch + urdf2gl(0.019f, 0.0285f, -0.010f);
    addSTL("la2.stl", l_sho_roll);

    // l_el: parent=l_sho_roll, origin xyz="0.0 0.0904 -0.0001"
    glm::vec3 l_el = l_sho_roll + urdf2gl(0.0f, 0.0904f, -0.0001f);
    addSTL("la3.stl", l_el);

    // ===== HEAD =====
    // head_pan: parent=body_link, origin xyz="-0.001 0.0 0.1365"
    glm::vec3 head_pan = bodyPos + urdf2gl(-0.001f, 0.0f, 0.1365f);
    addSTL("h1.stl", head_pan);

    // head_tilt: parent=head_pan, origin xyz="0.010 0.019 0.0285"
    glm::vec3 head_tilt = head_pan + urdf2gl(0.010f, 0.019f, 0.0285f);
    addSTL("h2.stl", head_tilt);

    // Nameplate on pedestal
    obj->addPart(Mesh::createBox(0.3f, 0.04f, 0.01f), Material::darkPlastic(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH * 0.75f, 0.31f)));

    // Animation: arms wave + head pan
    // pivot(offset) = bodyPos + rotOP3 * (offset - bodyPos)
    auto mkT = [&](glm::vec3 off) -> glm::mat4 {
        glm::vec3 bp(0, bodyY, 0);
        return glm::translate(glm::mat4(1.0f), bp) * rotOP3 * glm::translate(glm::mat4(1.0f), off - bp);
    };
    auto pivot3 = [&](glm::vec3 off) -> glm::vec3 {
        glm::vec3 bp(0, bodyY, 0);
        return bp + glm::vec3(rotOP3 * glm::vec4(off - bp, 0.0f));
    };

    glm::mat4 t_ra1 = mkT(r_sho_pitch), t_ra2 = mkT(r_sho_roll), t_ra3 = mkT(r_el);
    glm::mat4 t_la1 = mkT(l_sho_pitch), t_la2 = mkT(l_sho_roll), t_la3 = mkT(l_el);
    glm::mat4 t_h1  = mkT(head_pan),    t_h2  = mkT(head_tilt);
    glm::vec3 rShP  = pivot3(r_sho_pitch);
    glm::vec3 lShP  = pivot3(l_sho_pitch);
    glm::vec3 hP    = pivot3(head_pan);

    obj->setAnimation([=](std::vector<MeshPart>& parts, float t) {
        auto pivRot = [](glm::vec3 p, float a, glm::vec3 ax) -> glm::mat4 {
            return glm::translate(glm::mat4(1.0f), p)
                 * glm::rotate(glm::mat4(1.0f), a, ax)
                 * glm::translate(glm::mat4(1.0f), -p);
        };
        float arm = std::sin(t * 2.0f) * glm::radians(40.0f);
        glm::mat4 rA = pivRot(rShP,  arm, {0,1,0});
        glm::mat4 lA = pivRot(lShP, -arm, {0,1,0});
        parts[16].localTransform = rA * t_ra1;
        parts[17].localTransform = rA * t_ra2;
        parts[18].localTransform = rA * t_ra3;
        parts[19].localTransform = lA * t_la1;
        parts[20].localTransform = lA * t_la2;
        parts[21].localTransform = lA * t_la3;
        float head = std::sin(t * 1.5f) * glm::radians(30.0f);
        glm::mat4 hR = pivRot(hP, head, {0,1,0});
        parts[22].localTransform = hR * t_h1;
        parts[23].localTransform = hR * t_h2;
    });

    objects.push_back(std::move(obj));
}

void Scene::buildTurtleBot3()
{
    auto obj = std::make_unique<SceneObject>(
        "TurtleBot3 Burger",
        "Robot mobile TurtleBot3 Burger dari ROBOTIS.\n"
        "Platform riset ROS (Robot Operating System).\n"
        "Sensor: LiDAR 360\xC2\xB0, IMU, encoder roda.\n"
        "Digunakan untuk belajar navigasi & SLAM.",
        glm::vec3(10.0f, 0.0f, 5.0f), 3.5f);

    float pedH = 0.9f;

    // Display pedestal
    obj->addPart(Mesh::createBox(0.8f, pedH, 0.8f), Material::concrete(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH / 2, 0)));
    obj->addPart(Mesh::createBox(0.85f, 0.02f, 0.85f), Material::metal(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH + 0.01f, 0)));

    float turtleScale = 4.0f;
    auto meshes = loadGLTFColored("../res/models/turtlebot3/turtlebot3_burger.gltf", turtleScale);

    // After Assimp parsing and applying the 4.0 scale, the exact minimum Y is -0.130f.
    // We shift it up by exactly +0.130f so the bottom rests perfectly on the pedestal.
    float turtleYOffset = 0.130f; 
    glm::vec3 basePos(0, pedH + 0.02f + turtleYOffset, 0);
    glm::mat4 t = glm::translate(glm::mat4(1.0f), basePos);

    for (auto &gm : meshes)
    {
        glm::vec3 c = gm.color;
        Material mat = {{c.r * 0.3f, c.g * 0.3f, c.b * 0.3f}, {c.r, c.g, c.b}, {0.4f, 0.4f, 0.4f}, 32.0f};
        obj->addPart(std::move(gm.mesh), mat, t);
    }

    // Animation: None (Stationary)
    float turtleY = pedH + 0.02f + turtleYOffset;
    obj->setAnimation([=](std::vector<MeshPart>& parts, float time) {
        glm::mat4 staticT = glm::translate(glm::mat4(1.0f), glm::vec3(0, turtleY, 0));
        for (int i = 2; i < (int)parts.size(); i++)
            parts[i].localTransform = staticT;
    });

    objects.push_back(std::move(obj));
}

void Scene::buildHROS1(glm::vec3 pos, const std::string &unitName)
{
    bool isEndo = (unitName == "Endo");
    std::string modelDir = isEndo ? "../res/models/hros1_endo/" : "../res/models/hros1_orion/";
    std::string robotName = isEndo ? "HR-OS1 Endo" : "HR-OS1 Orion";
    std::string desc = isEndo ?
        "Robot humanoid HR-OS1 Endo (Interbotix).\n"
        "Endo-skeleton tanpa shell cover.\n"
        "Aktuator: Dynamixel servo motors.\n"
        "Platform riset bipedal & edukasi." :
        "Robot humanoid HR-OS1 Orion (Interbotix).\n"
        "Versi lengkap dengan shell 3D-printed.\n"
        "Aktuator: Dynamixel servo motors.\n"
        "Platform riset bipedal & edukasi.";

    auto obj = std::make_unique<SceneObject>(robotName, desc, pos, 3.5f);

    float pedH = 0.9f;

    // Display pedestal
    obj->addPart(Mesh::createBox(0.8f, pedH, 0.8f), Material::concrete(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH / 2, 0)));
    obj->addPart(Mesh::createBox(0.85f, 0.02f, 0.85f), Material::metal(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH + 0.01f, 0)));

    // Scale 2x real size so ~350mm robot is ~0.7m tall
    float modelScale = 0.002f;
    auto meshes = Mesh::loadGLTF(modelDir + "scene.gltf", modelScale);

    float yOffset = pedH + 0.02f + (isEndo ? 0.231f * 2.0f : 0.192f * 2.0f);

    Material robotGrey = {{0.15f, 0.15f, 0.15f}, {0.6f, 0.6f, 0.6f}, {0.8f, 0.8f, 0.8f}, 32.0f};

    glm::mat4 rot = isEndo
        ? glm::mat4(1.0f)
        : glm::rotate(glm::mat4(1.0f), glm::radians(180.0f), glm::vec3(0, 1, 0));

    for (auto &mesh : meshes)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(0, yOffset, 0)) * rot;
        obj->addPart(std::move(mesh), robotGrey, t);
    }

    // Animation: bob + slow spin (GLTF is flat; can't animate individual joints)
    obj->setAnimation([=](std::vector<MeshPart>& parts, float t) {
        float bob  = std::sin(t * 1.5f) * 0.03f;
        float spin = t * 0.5f;
        glm::mat4 newT = glm::translate(glm::mat4(1.0f), glm::vec3(0, yOffset + bob, 0))
                       * glm::rotate(glm::mat4(1.0f), spin, glm::vec3(0,1,0))
                       * rot;
        for (int i = 2; i < (int)parts.size(); i++)
            parts[i].localTransform = newT;
    });

    objects.push_back(std::move(obj));
}

void Scene::buildThormang3()
{
    auto obj = std::make_unique<SceneObject>(
        "ROBOTIS THORMANG3 Humanoid",
        "Robot humanoid ukuran penuh ROBOTIS THORMANG3.\n"
        "Tinggi 1.3m, berat 35kg, 30+ DOF.\n"
        "Aktuator: Dynamixel PRO series.\n"
        "Platform riset untuk manipulasi & navigasi.",
        glm::vec3(10.0f, 0.0f, 11.0f), 4.0f);

    const std::string meshPath = "../res/models/thormang3/meshes/";
    const float s = 0.001f; // STL is in mm, convert to meters
    Material robotGrey = {{0.15f, 0.15f, 0.15f}, {0.6f, 0.6f, 0.6f}, {0.8f, 0.8f, 0.8f}, 32.0f};

    auto urdf2gl = [](float ux, float uy, float uz) -> glm::vec3 {
        return glm::vec3(ux, uz, -uy);
    };

    float pedH = 0.9f;

    // Display pedestal
    obj->addPart(Mesh::createBox(0.8f, pedH, 0.8f), Material::concrete(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH / 2, 0)));
    obj->addPart(Mesh::createBox(0.85f, 0.02f, 0.85f), Material::metal(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH + 0.01f, 0)));

    // Pelvis is 0.723m above pedestal top
    float pelvisY = pedH + 0.02f + 0.723f;
    glm::vec3 pelvisPos(0, pelvisY, 0);

    glm::mat4 rot90 = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0, 1, 0));

    auto addSTL = [&](const std::string &file, glm::vec3 offset) {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), pelvisPos) * rot90 * glm::translate(glm::mat4(1.0f), offset - pelvisPos);
        obj->addPart(Mesh::loadSTL(meshPath + file, s), robotGrey, t);
    };

    // ===== PELVIS (root) =====
    addSTL("robotis_pelvis_link.stl", pelvisPos);

    // ===== TORSO =====
    // torso_y: parent=pelvis_link, xyz="0 0 0.1705"
    glm::vec3 chest = pelvisPos + urdf2gl(0.0f, 0.0f, 0.1705f);
    addSTL("robotis_chest_link.stl", chest);

    // ===== HEAD (from chest_link) =====
    // head_y: xyz="0.0 0.0 0.229"
    glm::vec3 head_y = chest + urdf2gl(0.0f, 0.0f, 0.229f);
    addSTL("robotis_head_y_link.stl", head_y);

    // head_p: xyz="0.0 -0.045 0.039"
    glm::vec3 head_p = head_y + urdf2gl(0.0f, -0.045f, 0.039f);
    addSTL("robotis_head_p_link.stl", head_p);

    // ===== LEFT LEG (from pelvis_link) =====
    // l_leg_hip_y: xyz="0.0 0.093 -0.018"
    glm::vec3 l_hip_y = pelvisPos + urdf2gl(0.0f, 0.093f, -0.018f);
    addSTL("robotis_l_leg_hip_y_link.stl", l_hip_y);

    // l_leg_hip_r: xyz="0.057 0.0 -0.075"
    glm::vec3 l_hip_r = l_hip_y + urdf2gl(0.057f, 0.0f, -0.075f);
    addSTL("robotis_l_leg_hip_r_link.stl", l_hip_r);

    // l_leg_hip_p: xyz="-0.057 0.033 0.0"
    glm::vec3 l_hip_p = l_hip_r + urdf2gl(-0.057f, 0.033f, 0.0f);
    addSTL("robotis_l_leg_hip_p_link.stl", l_hip_p);

    // l_leg_kn_p: xyz="0.0 0.06 -0.3"
    glm::vec3 l_knee = l_hip_p + urdf2gl(0.0f, 0.06f, -0.3f);
    addSTL("robotis_l_leg_kn_p_link.stl", l_knee);

    // l_leg_an_p: xyz="0.0 -0.06 -0.3"
    glm::vec3 l_ank_p = l_knee + urdf2gl(0.0f, -0.06f, -0.3f);
    addSTL("robotis_l_leg_an_p_link.stl", l_ank_p);

    // l_leg_an_r: xyz="0.057 -0.033 0.0"
    glm::vec3 l_ank_r = l_ank_p + urdf2gl(0.057f, -0.033f, 0.0f);
    addSTL("robotis_l_leg_an_r_link.stl", l_ank_r);

    // l_leg_ft: xyz="-0.057 0.0 -0.087"
    glm::vec3 l_foot = l_ank_r + urdf2gl(-0.057f, 0.0f, -0.087f);
    addSTL("robotis_l_leg_foot.stl", l_foot);

    // ===== RIGHT LEG (from pelvis_link) =====
    // r_leg_hip_y: xyz="0.0 -0.093 -0.018"
    glm::vec3 r_hip_y = pelvisPos + urdf2gl(0.0f, -0.093f, -0.018f);
    addSTL("robotis_r_leg_hip_y_link.stl", r_hip_y);

    // r_leg_hip_r: xyz="0.057 0.0 -0.075"
    glm::vec3 r_hip_r = r_hip_y + urdf2gl(0.057f, 0.0f, -0.075f);
    addSTL("robotis_r_leg_hip_r_link.stl", r_hip_r);

    // r_leg_hip_p: xyz="-0.057 -0.033 0.0"
    glm::vec3 r_hip_p = r_hip_r + urdf2gl(-0.057f, -0.033f, 0.0f);
    addSTL("robotis_r_leg_hip_p_link.stl", r_hip_p);

    // r_leg_kn_p: xyz="0.0 -0.06 -0.3"
    glm::vec3 r_knee = r_hip_p + urdf2gl(0.0f, -0.06f, -0.3f);
    addSTL("robotis_r_leg_kn_p_link.stl", r_knee);

    // r_leg_an_p: xyz="0.0 0.06 -0.3"
    glm::vec3 r_ank_p = r_knee + urdf2gl(0.0f, 0.06f, -0.3f);
    addSTL("robotis_r_leg_an_p_link.stl", r_ank_p);

    // r_leg_an_r: xyz="0.057 0.033 0.0"
    glm::vec3 r_ank_r = r_ank_p + urdf2gl(0.057f, 0.033f, 0.0f);
    addSTL("robotis_r_leg_an_r_link.stl", r_ank_r);

    // r_leg_ft: xyz="-0.057 0.0 -0.087"
    glm::vec3 r_foot = r_ank_r + urdf2gl(-0.057f, 0.0f, -0.087f);
    addSTL("robotis_r_leg_foot.stl", r_foot);

    // ===== LEFT ARM (from chest_link) =====
    // l_arm_sh_p1: xyz="0.0 0.152 0.16"
    glm::vec3 l_sh_p1 = chest + urdf2gl(0.0f, 0.152f, 0.16f);
    addSTL("robotis_l_arm_sh_p1_link.stl", l_sh_p1);

    // l_arm_sh_r: xyz="0.057 0.060 -0.039"
    glm::vec3 l_sh_r = l_sh_p1 + urdf2gl(0.057f, 0.060f, -0.039f);
    addSTL("robotis_l_arm_sh_r_link.stl", l_sh_r);

    // l_arm_sh_p2: xyz="-0.057 0.033 0.0"
    glm::vec3 l_sh_p2 = l_sh_r + urdf2gl(-0.057f, 0.033f, 0.0f);
    addSTL("robotis_l_arm_sh_p2_link.stl", l_sh_p2);

    // l_arm_el_y: xyz="0.030 0.187 0.057"
    glm::vec3 l_el = l_sh_p2 + urdf2gl(0.030f, 0.187f, 0.057f);
    addSTL("robotis_l_arm_el_y_link.stl", l_el);

    // l_arm_wr_r: xyz="0.171 0.030 -0.057"
    glm::vec3 l_wr_r = l_el + urdf2gl(0.171f, 0.030f, -0.057f);
    addSTL("robotis_l_arm_wr_r_link.stl", l_wr_r);

    // l_arm_wr_y: xyz="0.039 0.0 0.045"
    glm::vec3 l_wr_y = l_wr_r + urdf2gl(0.039f, 0.0f, 0.045f);
    addSTL("robotis_l_arm_wr_y_link.stl", l_wr_y);

    // l_arm_wr_p: xyz="0.045 -0.045 -0.045"
    glm::vec3 l_wr_p = l_wr_y + urdf2gl(0.045f, -0.045f, -0.045f);
    addSTL("robotis_l_arm_wr_p_link.stl", l_wr_p);

    // l_arm_grip: xyz="0.0877 0.0583 0.0" (from wr_p)
    glm::vec3 l_grip = l_wr_p + urdf2gl(0.0877f, 0.0583f, 0.0f);
    addSTL("robotis_l_arm_grip_link.stl", l_grip);

    // l_arm_grip_1: xyz="0.0877 0.0317 0.0" (from wr_p)
    glm::vec3 l_grip1 = l_wr_p + urdf2gl(0.0877f, 0.0317f, 0.0f);
    addSTL("robotis_l_arm_grip_1_link.stl", l_grip1);

    // ===== RIGHT ARM (from chest_link) =====
    // r_arm_sh_p1: xyz="0.0 -0.152 0.16"
    glm::vec3 r_sh_p1 = chest + urdf2gl(0.0f, -0.152f, 0.16f);
    addSTL("robotis_r_arm_sh_p1_link.stl", r_sh_p1);

    // r_arm_sh_r: xyz="0.057 -0.060 -0.039"
    glm::vec3 r_sh_r = r_sh_p1 + urdf2gl(0.057f, -0.060f, -0.039f);
    addSTL("robotis_r_arm_sh_r_link.stl", r_sh_r);

    // r_arm_sh_p2: xyz="-0.057 -0.033 0.0"
    glm::vec3 r_sh_p2 = r_sh_r + urdf2gl(-0.057f, -0.033f, 0.0f);
    addSTL("robotis_r_arm_sh_p2_link.stl", r_sh_p2);

    // r_arm_el_y: xyz="0.030 -0.187 0.057"
    glm::vec3 r_el = r_sh_p2 + urdf2gl(0.030f, -0.187f, 0.057f);
    addSTL("robotis_r_arm_el_y_link.stl", r_el);

    // r_arm_wr_r: xyz="0.171 -0.030 -0.057"
    glm::vec3 r_wr_r = r_el + urdf2gl(0.171f, -0.030f, -0.057f);
    addSTL("robotis_r_arm_wr_r_link.stl", r_wr_r);

    // r_arm_wr_y: xyz="0.039 0.0 0.045"
    glm::vec3 r_wr_y = r_wr_r + urdf2gl(0.039f, 0.0f, 0.045f);
    addSTL("robotis_r_arm_wr_y_link.stl", r_wr_y);

    // r_arm_wr_p: xyz="0.045 0.045 -0.045"
    glm::vec3 r_wr_p = r_wr_y + urdf2gl(0.045f, 0.045f, -0.045f);
    addSTL("robotis_r_arm_wr_p_link.stl", r_wr_p);

    // r_arm_grip: xyz="0.0877 -0.0583 0.0" (from wr_p)
    glm::vec3 r_grip = r_wr_p + urdf2gl(0.0877f, -0.0583f, 0.0f);
    addSTL("robotis_r_arm_grip_1_link.stl", r_grip);

    // r_arm_grip_1: xyz="0.0877 -0.0317 0.0" (from wr_p)
    glm::vec3 r_grip1 = r_wr_p + urdf2gl(0.0877f, -0.0317f, 0.0f);
    addSTL("robotis_r_arm_grip_link.stl", r_grip1);

    // Nameplate on pedestal
    obj->addPart(Mesh::createBox(0.3f, 0.04f, 0.01f), Material::darkPlastic(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH * 0.75f, 0.31f)));

    // Animation: arms wave + head pan
    auto mkT3 = [&](glm::vec3 off) -> glm::mat4 {
        return glm::translate(glm::mat4(1.0f), pelvisPos) * rot90
             * glm::translate(glm::mat4(1.0f), off - pelvisPos);
    };
    auto pivot3 = [&](glm::vec3 off) -> glm::vec3 {
        return pelvisPos + glm::vec3(rot90 * glm::vec4(off - pelvisPos, 0.0f));
    };

    // Capture base transforms for all left arm parts (20-28) and right arm (29-37) and head (4-5)
    glm::mat4 bt[18];  // 0-8 = left arm, 9-17 = right arm
    bt[0]=mkT3(l_sh_p1); bt[1]=mkT3(l_sh_r); bt[2]=mkT3(l_sh_p2); bt[3]=mkT3(l_el);
    bt[4]=mkT3(l_wr_r);  bt[5]=mkT3(l_wr_y); bt[6]=mkT3(l_wr_p);  bt[7]=mkT3(l_grip); bt[8]=mkT3(l_grip1);
    bt[9]=mkT3(r_sh_p1); bt[10]=mkT3(r_sh_r); bt[11]=mkT3(r_sh_p2); bt[12]=mkT3(r_el);
    bt[13]=mkT3(r_wr_r); bt[14]=mkT3(r_wr_y); bt[15]=mkT3(r_wr_p); bt[16]=mkT3(r_grip); bt[17]=mkT3(r_grip1);
    glm::mat4 t_hy = mkT3(head_y), t_hp = mkT3(head_p);
    glm::vec3 lShP3 = pivot3(l_sh_p1);
    glm::vec3 rShP3 = pivot3(r_sh_p1);
    glm::vec3 hP3   = pivot3(head_y);

    obj->setAnimation([=](std::vector<MeshPart>& parts, float t) {
        auto pivRot = [](glm::vec3 p, float a, glm::vec3 ax) -> glm::mat4 {
            return glm::translate(glm::mat4(1.0f), p)
                 * glm::rotate(glm::mat4(1.0f), a, ax)
                 * glm::translate(glm::mat4(1.0f), -p);
        };
        float arm = std::sin(t * 1.8f) * glm::radians(35.0f);
        glm::mat4 lA = pivRot(lShP3,  arm, {0,1,0});
        glm::mat4 rA = pivRot(rShP3, -arm, {0,1,0});
        for (int i = 0; i < 9; i++) parts[20+i].localTransform = lA * bt[i];
        for (int i = 0; i < 9; i++) parts[29+i].localTransform = rA * bt[9+i];
        float head = std::sin(t * 1.2f) * glm::radians(25.0f);
        glm::mat4 hR = pivRot(hP3, head, {0,1,0});
        parts[4].localTransform = hR * t_hy;
        parts[5].localTransform = hR * t_hp;
    });

    objects.push_back(std::move(obj));
}

void Scene::buildHusky()
{
    auto obj = std::make_unique<SceneObject>(
        "Clearpath Husky A300",
        "Robot ground vehicle Clearpath Husky A300.\n"
        "Platform riset outdoor bertenaga baterai.\n"
        "Payload 75 kg, 4 roda diferensial drive.\n"
        "Mendukung ROS 2, sensor LiDAR, kamera, GPS.",
        glm::vec3(16.0f, 0.0f, 11.0f), 4.0f);

    float pedH = 0.9f;

    // Display pedestal
    obj->addPart(Mesh::createBox(0.8f, pedH, 0.8f), Material::concrete(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH / 2, 0)));
    obj->addPart(Mesh::createBox(0.85f, 0.02f, 0.85f), Material::metal(),
                 glm::translate(glm::mat4(1.0f), glm::vec3(0, pedH + 0.01f, 0)));

    auto meshes = loadGLTFColored("../res/models/husky/scene.gltf", 0.001f);

    float tableTop = pedH + 0.02f;
    // Model is Y-up. Wheels bottom at Y=-349mm = -0.349m.
    glm::mat4 t = glm::translate(glm::mat4(1.0f), glm::vec3(0, tableTop + 0.17f, 0));


    for (auto &gm : meshes)
    {
        glm::vec3 c = gm.color;
        Material mat = {{c.r * 0.3f, c.g * 0.3f, c.b * 0.3f}, {c.r, c.g, c.b}, {0.4f, 0.4f, 0.4f}, 16.0f};
        obj->addPart(std::move(gm.mesh), mat, t);
    }

    float huskyY = tableTop + 0.17f;
    obj->setAnimation([=](std::vector<MeshPart>& parts, float t_anim) {
        float bob  = std::sin(t_anim * 2.0f) * 0.02f;
        float spin = t_anim * 0.4f;
        glm::mat4 newT = glm::translate(glm::mat4(1.0f), glm::vec3(0, huskyY + bob, 0))
                       * glm::rotate(glm::mat4(1.0f), spin, glm::vec3(0, 1, 0));
        
        for (int i = 2; i < (int)parts.size(); i++)
            parts[i].localTransform = newT;
    });

    objects.push_back(std::move(obj));
}
