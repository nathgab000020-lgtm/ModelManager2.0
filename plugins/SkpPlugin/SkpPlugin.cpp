#include "SkpPlugin.h"
#include <iostream>
#include <vector>
#include <SketchUpAPI/sketchup.h>

// Helper to apply SUTransformation to a SUPoint3D
SUPoint3D TransformPoint(const SUPoint3D& point, const SUTransformation& transform) {
    SUPoint3D result;
    result.x = transform.values[0] * point.x + transform.values[4] * point.y + transform.values[8] * point.z + transform.values[12];
    result.y = transform.values[1] * point.x + transform.values[5] * point.y + transform.values[9] * point.z + transform.values[13];
    result.z = transform.values[2] * point.x + transform.values[6] * point.y + transform.values[10] * point.z + transform.values[14];
    return result;
}

// Helper to apply SUTransformation to a SUVector3D (ignores translation)
SUVector3D TransformVector(const SUVector3D& vector, const SUTransformation& transform) {
    SUVector3D result;
    result.x = transform.values[0] * vector.x + transform.values[4] * vector.y + transform.values[8] * vector.z;
    result.y = transform.values[1] * vector.x + transform.values[5] * vector.y + transform.values[9] * vector.z;
    result.z = transform.values[2] * vector.x + transform.values[6] * vector.y + transform.values[10] * vector.z;
    return result;
}

// Helper to multiply two SUTransformations
SUTransformation MultiplyTransforms(const SUTransformation& t1, const SUTransformation& t2) {
    SUTransformation result;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result.values[i + j * 4] = 
                t1.values[i + 0 * 4] * t2.values[0 + j * 4] +
                t1.values[i + 1 * 4] * t2.values[1 + j * 4] +
                t1.values[i + 2 * 4] * t2.values[2 + j * 4] +
                t1.values[i + 3 * 4] * t2.values[3 + j * 4];
        }
    }
    return result;
}

void ProcessEntitiesHierarchy(SUEntitiesRef entities, int parentNodeId, AddMeshToNodeCallback meshCb, AddNodeCallback nodeCb) {
    if (SUIsInvalid(entities)) return;

    // 1. Process Faces in the current scope
    size_t faceCount = 0;
    SUEntitiesGetNumFaces(entities, &faceCount);
    if (faceCount > 0) {
        std::vector<SUFaceRef> faces(faceCount);
        SUEntitiesGetFaces(entities, faceCount, &faces[0], &faceCount);

        std::vector<Vertex> meshVertices;
        std::vector<unsigned int> meshIndices;

        for (size_t i = 0; i < faceCount; i++) {
            if (SUIsInvalid(faces[i])) continue;
            SUMeshHelperRef meshHelper = SU_INVALID;
            if (SUMeshHelperCreate(&meshHelper, faces[i]) != SU_ERROR_NONE) continue;

            size_t vCount = 0, tCount = 0;
            SUMeshHelperGetNumVertices(meshHelper, &vCount);
            SUMeshHelperGetNumTriangles(meshHelper, &tCount);

            if (vCount > 0 && tCount > 0) {
                std::vector<SUPoint3D> points(vCount);
                std::vector<SUVector3D> normals(vCount);
                SUMeshHelperGetVertices(meshHelper, vCount, &points[0], &vCount);
                SUMeshHelperGetNormals(meshHelper, vCount, &normals[0], &vCount);

                size_t iCount = tCount * 3;
                std::vector<size_t> indices(iCount);
                SUMeshHelperGetVertexIndices(meshHelper, iCount, &indices[0], &iCount);

                unsigned int baseIndex = (unsigned int)meshVertices.size();
                for (size_t j = 0; j < vCount; j++) {
                    Vertex v;
                    // Native SketchUp Coordinates (Z-up)
                    v.position = glm::vec3(points[j].x, points[j].y, points[j].z);
                    v.normal = glm::normalize(glm::vec3(normals[j].x, normals[j].y, normals[j].z));
                    v.texCoords = glm::vec2(0.0f);
                    v.color = glm::vec4(1.0f);
                    meshVertices.push_back(v);
                }
                for (size_t j = 0; j < iCount; j++) {
                    meshIndices.push_back(baseIndex + (unsigned int)indices[j]);
                }
            }
            SUMeshHelperRelease(&meshHelper);
        }

        if (!meshVertices.empty()) {
            meshCb(meshVertices.data(), meshVertices.size(), meshIndices.data(), meshIndices.size(), parentNodeId);
        }
    }

    // 2. Process Groups
    size_t groupCount = 0;
    SUEntitiesGetNumGroups(entities, &groupCount);
    if (groupCount > 0) {
        std::vector<SUGroupRef> groups(groupCount);
        SUEntitiesGetGroups(entities, groupCount, &groups[0], &groupCount);
        for (size_t i = 0; i < groupCount; i++) {
            SUTransformation transform;
            SUGroupGetTransform(groups[i], &transform);
            
            SUStringRef nameRef = SU_INVALID;
            SUStringCreate(&nameRef);
            SUGroupGetName(groups[i], &nameRef);
            size_t nameLen = 0;
            SUStringGetUTF8Length(nameRef, &nameLen);
            std::vector<char> nameBuf(nameLen + 1, 0);
            SUStringGetUTF8(nameRef, nameLen + 1, &nameBuf[0], &nameLen);
            SUStringRelease(&nameRef);

            std::string name = nameBuf[0] ? nameBuf.data() : "Group " + std::to_string(i);
            
            float floatTransform[16];
            for (int k = 0; k < 16; k++) floatTransform[k] = (float)transform.values[k];
            int nodeId = nodeCb(name.c_str(), parentNodeId, floatTransform, nullptr);
            
            // Set as group/container (no prototype)
            // (Assumed that groups don't share definitions in this plugin's logic)
            
            SUEntitiesRef groupEntities = SU_INVALID;
            SUGroupGetEntities(groups[i], &groupEntities);
            ProcessEntitiesHierarchy(groupEntities, nodeId, meshCb, nodeCb);
        }
    }

    // 3. Process Component Instances
    size_t instanceCount = 0;
    SUEntitiesGetNumInstances(entities, &instanceCount);
    if (instanceCount > 0) {
        std::vector<SUComponentInstanceRef> instances(instanceCount);
        SUEntitiesGetInstances(entities, instanceCount, &instances[0], &instanceCount);
        for (size_t i = 0; i < instanceCount; i++) {
            SUTransformation transform;
            SUComponentInstanceGetTransform(instances[i], &transform);
            
            SUComponentDefinitionRef definition = SU_INVALID;
            SUComponentInstanceGetDefinition(instances[i], &definition);
            
            SUStringRef nameRef = SU_INVALID;
            SUStringCreate(&nameRef);
            SUComponentDefinitionGetName(definition, &nameRef);
            size_t nameLen = 0;
            SUStringGetUTF8Length(nameRef, &nameLen);
            std::vector<char> nameBuf(nameLen + 1, 0);
            SUStringGetUTF8(nameRef, nameLen + 1, &nameBuf[0], &nameLen);
            SUStringRelease(&nameRef);

            std::string name = nameBuf[0] ? nameBuf.data() : "Component " + std::to_string(i);

            SUStringRef defNameRef = SU_INVALID;
            SUStringCreate(&defNameRef);
            SUComponentDefinitionGetName(definition, &defNameRef);
            size_t defNameLen = 0;
            SUStringGetUTF8Length(defNameRef, &defNameLen);
            std::vector<char> defNameBuf(defNameLen + 1, 0);
            SUStringGetUTF8(defNameRef, defNameLen + 1, &defNameBuf[0], &defNameLen);
            SUStringRelease(&defNameRef);
            
            std::string defName = defNameBuf[0] ? defNameBuf.data() : "Def_" + std::to_string(i);

            float floatTransform[16];
            for (int k = 0; k < 16; k++) floatTransform[k] = (float)transform.values[k];
            int nodeId = nodeCb(name.c_str(), parentNodeId, floatTransform, defName.c_str());
            
            SUEntitiesRef defEntities = SU_INVALID;
            SUComponentDefinitionGetEntities(definition, &defEntities);
            ProcessEntitiesHierarchy(defEntities, nodeId, meshCb, nodeCb);
        }
    }
}

void ProcessEntitiesFlat(SUEntitiesRef entities, SUTransformation transform, AddMeshCallback callback) {
    if (SUIsInvalid(entities)) return;
    
    // Process Faces
    size_t faceCount = 0;
    SUEntitiesGetNumFaces(entities, &faceCount);
    if (faceCount > 0) {
        std::vector<SUFaceRef> faces(faceCount);
        SUEntitiesGetFaces(entities, faceCount, &faces[0], &faceCount);
        std::vector<Vertex> meshVertices;
        std::vector<unsigned int> meshIndices;

        for (size_t i = 0; i < faceCount; i++) {
            if (SUIsInvalid(faces[i])) continue;
            SUMeshHelperRef meshHelper = SU_INVALID;
            if (SUMeshHelperCreate(&meshHelper, faces[i]) != SU_ERROR_NONE) continue;
            size_t vCount = 0, tCount = 0;
            SUMeshHelperGetNumVertices(meshHelper, &vCount);
            SUMeshHelperGetNumTriangles(meshHelper, &tCount);

            if (vCount > 0 && tCount > 0) {
                std::vector<SUPoint3D> points(vCount);
                std::vector<SUVector3D> normals(vCount);
                SUMeshHelperGetVertices(meshHelper, vCount, &points[0], &vCount);
                SUMeshHelperGetNormals(meshHelper, vCount, &normals[0], &vCount);
                size_t iCount = tCount * 3;
                std::vector<size_t> indices(iCount);
                SUMeshHelperGetVertexIndices(meshHelper, iCount, &indices[0], &iCount);

                unsigned int baseIndex = (unsigned int)meshVertices.size();
                for (size_t j = 0; j < vCount; j++) {
                    Vertex v;
                    SUPoint3D p = TransformPoint(points[j], transform);
                    SUVector3D n = TransformVector(normals[j], transform);
                    v.position = glm::vec3(p.x, p.y, p.z);
                    v.normal = glm::normalize(glm::vec3(n.x, n.y, n.z));
                    v.color = glm::vec4(1.0f);
                    v.texCoords = glm::vec2(0.0f);
                    meshVertices.push_back(v);
                }
                for (size_t j = 0; j < iCount; j++) meshIndices.push_back(baseIndex + (unsigned int)indices[j]);
            }
            SUMeshHelperRelease(&meshHelper);
        }
        if (!meshVertices.empty()) callback(meshVertices.data(), meshVertices.size(), meshIndices.data(), meshIndices.size());
    }

    // Process Groups
    size_t groupCount = 0;
    SUEntitiesGetNumGroups(entities, &groupCount);
    if (groupCount > 0) {
        std::vector<SUGroupRef> groups(groupCount);
        SUEntitiesGetGroups(entities, groupCount, &groups[0], &groupCount);
        for (size_t i = 0; i < groupCount; i++) {
            SUTransformation groupTransform;
            SUGroupGetTransform(groups[i], &groupTransform);
            SUTransformation combined = MultiplyTransforms(transform, groupTransform);
            SUEntitiesRef groupEntities = SU_INVALID;
            SUGroupGetEntities(groups[i], &groupEntities);
            ProcessEntitiesFlat(groupEntities, combined, callback);
        }
    }

    // Process Instances
    size_t instanceCount = 0;
    SUEntitiesGetNumInstances(entities, &instanceCount);
    if (instanceCount > 0) {
        std::vector<SUComponentInstanceRef> instances(instanceCount);
        SUEntitiesGetInstances(entities, instanceCount, &instances[0], &instanceCount);
        for (size_t i = 0; i < instanceCount; i++) {
            SUTransformation instTransform;
            SUComponentInstanceGetTransform(instances[i], &instTransform);
            SUTransformation combined = MultiplyTransforms(transform, instTransform);
            SUComponentDefinitionRef def = SU_INVALID;
            SUComponentInstanceGetDefinition(instances[i], &def);
            SUEntitiesRef defEntities = SU_INVALID;
            SUComponentDefinitionGetEntities(def, &defEntities);
            ProcessEntitiesFlat(defEntities, combined, callback);
        }
    }
}

extern "C" {
    PLUGIN_API void InitializePlugin() {
        SUInitialize();
        std::cout << "SketchUp Plugin Initialized: SketchUp C SDK Loaded." << std::endl;
    }

    PLUGIN_API void ShutdownPlugin() {
        SUTerminate();
        std::cout << "SketchUp Plugin Shutdown: Resources released." << std::endl;
    }

    PLUGIN_API const char* GetPluginName() {
        return "SketchUp File Importer (Native SDK)";
    }

    PLUGIN_API const char* GetSupportedExtensions() {
        return "skp";
    }

    PLUGIN_API bool LoadModelData(const char* path, AddMeshCallback callback) {
        SUModelRef model = SU_INVALID;
        SUResult res = SUModelCreateFromFile(&model, path);
        if (res != SU_ERROR_NONE) return false;

        SUEntitiesRef entities = SU_INVALID;
        SUModelGetEntities(model, &entities);

        // Root transformation: Convert SketchUp Z-up to OpenGL Y-up
        // Rotation of -90 around X axis
        SUTransformation rootTransform;
        rootTransform.values[0] = 1.0; rootTransform.values[4] = 0.0; rootTransform.values[8] = 0.0; rootTransform.values[12] = 0.0;
        rootTransform.values[1] = 0.0; rootTransform.values[5] = 0.0; rootTransform.values[9] = -1.0; rootTransform.values[13] = 0.0;
        rootTransform.values[2] = 0.0; rootTransform.values[6] = 1.0; rootTransform.values[10] = 0.0; rootTransform.values[14] = 0.0;
        rootTransform.values[3] = 0.0; rootTransform.values[7] = 0.0; rootTransform.values[11] = 0.0; rootTransform.values[15] = 1.0;

        ProcessEntitiesFlat(entities, rootTransform, callback);

        SUModelRelease(&model);
        return true;
    }

    PLUGIN_API bool LoadModelHierarchy(const char* path, AddMeshToNodeCallback meshCb, AddNodeCallback nodeCb) {
        SUModelRef model = SU_INVALID;
        SUResult res = SUModelCreateFromFile(&model, path);
        if (res != SU_ERROR_NONE) return false;

        SUEntitiesRef entities = SU_INVALID;
        SUModelGetEntities(model, &entities);

        // Root transformation: Convert SketchUp Z-up to OpenGL Y-up
        // Rotation of -90 around X axis
        float zUpToYUp[16] = {
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, -1.0f, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f, 1.0f
        };

        // Create root node
        int rootId = nodeCb("Root", -1, zUpToYUp, nullptr);

        ProcessEntitiesHierarchy(entities, rootId, meshCb, nodeCb);

        SUModelRelease(&model);
        return true;
    }
}