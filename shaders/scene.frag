layout(location=0) out vec4 color;
layout(location=1) out vec4 path;
void main(){
    vec2 uv=(gl_FragCoord.xy+jitter()-.5*frame.xy)*2.*frame.z/frame.y;
    vec3 d=normalize(forwardDir+uv.x*rightDir+uv.y*upDir);
    vec3 c;
    float T=1.;
    path=vec4(0.);
    if(scene==0)c=sunScene(d);
    else if(scene==3)c=lensScene(d);
    else if(scene==4)c=driftScene(d,path.x);
    else c=volume(d,path,T);
    color=vec4(clamp(c,0.,300.),T);
}
