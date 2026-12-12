layout(binding=1) uniform sampler2D layer;
uniform float weight;
out vec4 color;
void main(){
    color=vec4(texelFetch(layer,ivec2(gl_FragCoord.xy),0).rgb*weight,1.);
}
