in vec3 energy;
in float size;
out vec4 color;
void main(){
    vec2 p=(gl_PointCoord-.5)*size;
    float r=length(p);
    float f=exp(-pow(r/(.64+.012*size),2.))+.008*exp(-r*9./size);
    f+=.022*smoothstep(9.,23.,size)*exp(-min(abs(p.x),abs(p.y))*2.6-r*6./size);
    color=vec4(energy*f*(1.-smoothstep(.39,.5,r/size)),0.);
}
