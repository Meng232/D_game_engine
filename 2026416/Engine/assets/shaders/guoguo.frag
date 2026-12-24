#version 330 core

out vec4 fragColor;

uniform float time;
void main() {
    
	float a = time /10;
	fragColor = vec4(time,0.0,time,1.0);
}
