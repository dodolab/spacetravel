layout(binding=3) uniform sampler2D hdr;
uniform float exposure;
uniform float cinematic;
in vec2 uv;
out vec4 color;
vec3 spread(float level){
    vec2 p=exp2(level)*.42/vec2(textureSize(hdr,0));
    return .25*(textureLod(hdr,uv+p,level).rgb+textureLod(hdr,uv-p,level).rgb+
                textureLod(hdr,uv+vec2(p.x,-p.y),level).rgb+textureLod(hdr,uv+vec2(-p.x,p.y),level).rgb);
}
void main(){
    float l=log2(float(textureSize(hdr,0).y)/1080.);
    vec3 c=textureLod(hdr,uv,0.).rgb;
    c+=.052*spread(2.+l)+.058*spread(4.+l)+.072*spread(6.+l)+.055*spread(8.+l);
    if(cinematic>0.){
        // A restrained horizontal optical flare, sampled in linear HDR.
        vec3 streak=vec3(0.);
        for(int i=-4;i<=4;i++){
            float w=exp(-float(i*i)*.20);
            vec3 light=textureLod(hdr,uv+vec2(float(i)*.014,0.),4.+l).rgb;
            streak+=max(light-vec3(.85/exposure),vec3(0.))*w;
        }
        c+=cinematic*(.026*streak*vec3(1.,.88,.72)+.055*spread(7.+l));
    }
    c*=exposure*(1.-.37*dot(uv-.5,uv-.5));
    // Soft photographic toe and highlight roll-off, followed by sRGB encoding.
    c=c*(2.51*c+.055)/(c*(2.43*c+.59)+.14);
    c=mix(12.92*c,1.055*pow(max(c,0.),vec3(1./2.4))-.055,greaterThan(c,vec3(.0031308)));
    float d=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5;
    color=vec4(c+d/255.,1.);
}
