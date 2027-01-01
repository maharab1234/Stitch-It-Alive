#ifndef KANTHA_MESH_TYPES_H
#define KANTHA_MESH_TYPES_H

// Mesh, mesh-builder, vertex-array, and shader-program resource types.

#include "core_types.h"

struct Vertex {
    glm::vec3 Pos;    // Position in the mesh's local space.
    glm::vec3 Normal; // Surface normal, used by the lit shader for lighting.
    glm::vec2 UV;     // Texture coordinates for the optional lit-shader texture.
};

// A triangulated mesh stored in a vertex array object for OpenGL 3.3 Core.
struct Mesh {
    vector<Vertex> vertices;
    vector<unsigned int> indices;
    GLuint VAO = 0, VBO = 0, EBO = 0;

    // Uploads the CPU-side arrays to a VAO/VBO/EBO once. Calling build()
    // again after the buffers exist is a no-op.
    void build() {
        if (VAO) return;
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                     indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Pos));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, UV));
        glBindVertexArray(0);
    }

    void draw() const {
        if (!VAO || indices.empty()) return;
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }

    void dispose() {
        if (VAO) glDeleteVertexArrays(1, &VAO);
        if (VBO) glDeleteBuffers(1, &VBO);
        if (EBO) glDeleteBuffers(1, &EBO);
        VAO = VBO = EBO = 0;
        vertices.clear();
        indices.clear();
    }
};

// Convenience builder for procedural primitive meshes.
struct MeshBuilder {
    vector<Vertex> vertices;
    vector<unsigned int> indices;

    unsigned int add(const glm::vec3& p, const glm::vec3& n, const glm::vec2& uv) {
        unsigned int i = (unsigned int)vertices.size();
        vertices.push_back({p, n, uv});
        return i;
    }

    void tri(const Vertex& a, const Vertex& b, const Vertex& c) {
        unsigned int base = add(a.Pos, a.Normal, a.UV);
        add(b.Pos, b.Normal, b.UV);
        add(c.Pos, c.Normal, c.UV);
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
    }

    // Splits a quad into the two triangles a-b-c and a-c-d, so vertices
    // should be supplied in perimeter order.
    void quad(const Vertex& a, const Vertex& b, const Vertex& c, const Vertex& d) {
        tri(a, b, c);
        tri(a, c, d);
    }

    // Axis-aligned box centred at c with half-extents h.
    void box(const glm::vec3& c, const glm::vec3& h) {
        struct Face { glm::vec3 n, u, v; };
        const Face faces[6] = {
            {{ 0, 0, 1}, { 1, 0, 0}, { 0, 1, 0}},
            {{ 0, 0,-1}, {-1, 0, 0}, { 0, 1, 0}},
            {{ 1, 0, 0}, { 0, 0,-1}, { 0, 1, 0}},
            {{-1, 0, 0}, { 0, 0, 1}, { 0, 1, 0}},
            {{ 0, 1, 0}, { 1, 0, 0}, { 0, 0,-1}},
            {{ 0,-1, 0}, { 1, 0, 0}, { 0, 0, 1}}
        };
        for (const Face& f : faces) {
            glm::vec3 p = c + f.n * h.z * (fabsf(f.n.z) > 0.5f ? 1.0f : 0.0f)
                            + f.n * h.x * (fabsf(f.n.x) > 0.5f ? 1.0f : 0.0f)
                            + f.n * h.y * (fabsf(f.n.y) > 0.5f ? 1.0f : 0.0f);
            glm::vec3 su = f.u * h.x * (fabsf(f.u.x) > 0.5f ? 1.0f : fabsf(f.u.z) > 0.5f ? 1.0f : 0.0f);
            glm::vec3 sv = f.v * h.y * (fabsf(f.v.y) > 0.5f ? 1.0f : fabsf(f.v.z) > 0.5f ? 1.0f : 0.0f);
            quad({p - su - sv, f.n, {0, 0}}, {p + su - sv, f.n, {1, 0}},
                 {p + su + sv, f.n, {1, 1}}, {p - su + sv, f.n, {0, 1}});
        }
    }

    // Copies the builder arrays into a Mesh and creates its GPU buffers.
    Mesh finish() {
        Mesh m;
        m.vertices = vertices;
        m.indices = indices;
        m.build();
        return m;
    }
};

// Compiled GLSL program with convenience uniform setters.
struct Shader {
    GLuint ID = 0;

    bool compile(const char* vsSrc, const char* fsSrc) {
        auto stage = [](GLenum type, const char* src) {
            GLuint s = glCreateShader(type);
            glShaderSource(s, 1, &src, nullptr);
            glCompileShader(s);
            GLint ok = 0;
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                char log[512];
                glGetShaderInfoLog(s, sizeof(log), nullptr, log);
                fprintf(stderr, "Shader compile error: %s\n", log);
                glDeleteShader(s);
                return 0u;
            }
            return s;
        };
        GLuint vs = stage(GL_VERTEX_SHADER, vsSrc);
        GLuint fs = stage(GL_FRAGMENT_SHADER, fsSrc);
        if (!vs || !fs) { if (vs) glDeleteShader(vs); if (fs) glDeleteShader(fs); return false; }
        ID = glCreateProgram();
        glAttachShader(ID, vs);
        glAttachShader(ID, fs);
        glLinkProgram(ID);
        GLint ok = 0;
        glGetProgramiv(ID, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[512];
            glGetProgramInfoLog(ID, sizeof(log), nullptr, log);
            fprintf(stderr, "Shader link error: %s\n", log);
            glDeleteProgram(ID);
            ID = 0;
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
        return ID != 0;
    }

    void use() const { if (ID) glUseProgram(ID); }
    void setMat4(const char* name, const glm::mat4& m) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name), 1, GL_FALSE, glm::value_ptr(m));
    }
    void setVec3(const char* name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(ID, name), 1, glm::value_ptr(v));
    }
    void setFloat(const char* name, float f) const {
        glUniform1f(glGetUniformLocation(ID, name), f);
    }
    void setInt(const char* name, int v) const {
        glUniform1i(glGetUniformLocation(ID, name), v);
    }
    void setBool(const char* name, bool b) const {
        glUniform1i(glGetUniformLocation(ID, name), b ? 1 : 0);
    }
    void dispose() { if (ID) glDeleteProgram(ID); ID = 0; }
};

#endif // KANTHA_MESH_TYPES_H
