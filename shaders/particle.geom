#version 430

#extension GL_EXT_geometry_shader4 : enable
#extension GL_EXT_gpu_shader4 : enable

layout ( points ) in;

// Shader de passage : passe de point vers point
//layout ( points ) out;
layout ( triangle_strip, max_vertices = 4 ) out;

// Les matrices peuvent être réutilisées
uniform mat4 mvp;

// Variables d'entrées : des tableaux
in vec3 initialVertPos[];

// Variables de sorties : des éléments uniques
out vec2 UV;

//Geometry Shader entry point
void main(void) {
	// Taille d'une particule
	float scale = 0.05;
	vec4 center = gl_in[0].gl_Position;

	vec2 offs[4];
	offs[0] = vec2(-scale, -scale); // BL
	offs[1] = vec2(-scale,  scale); // TL
	offs[2] = vec2( scale, -scale); // BR
	offs[3] = vec2( scale,  scale); // TR

	vec2 uvs[4];
	uvs[0] = vec2(0.0, 0.0);
	uvs[1] = vec2(0.0, 1.0);
	uvs[2] = vec2(1.0, 0.0);
	uvs[3] = vec2(1.0, 1.0);

	for (int i = 0; i < 4; ++i) {
		UV = uvs[i];
		// ajouter offset en clip space : vec4(offset * w, 0, 0)
		gl_Position = center + vec4(offs[i] * center.w, 0.0, 0.0);
		EmitVertex();
	}
	EndPrimitive();
}