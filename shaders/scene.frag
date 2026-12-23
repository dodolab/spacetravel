layout(location=0) out vec4 color;
layout(location=1) out vec4 path;
layout(location=2) out vec4 diskPath;
void main(){
    vec2 uv=(gl_FragCoord.xy+jitter()-.5*frame.xy)*2.*frame.z/frame.y;
    vec3 view=forwardDir+uv.x*rightDir+uv.y*upDir;
    vec3 d=normalize(view);
    vec3 c;
    float T=1.;
    path=vec4(0.);
    diskPath=vec4(1.);
    if(scene==1){
        float resolved=resolvedFraction();
        bool occulted=false;
        vec3 source=vec3(0.);
        if(resolved>0.)source=solarRadiance(d,occulted);
        float gain=1.+min(95.,.00048*sq(max(0.,length(solarEye)-12.)));
        c=source*(gain*resolved);
        if(occulted){
            path=vec4(-1.); // solid foreground, not an extinction sample
        }else{
            if(reveal<1.)c+=sky(d)*(.014*(1.-reveal));
            if(reveal>0.)c+=reveal*volume(d,path,diskPath,T);
        }
    }else if(scene==3){
        float pixel=2.*frame.z/(frame.y*length(view));
        vec3 rayDx=(rightDir-d*dot(d,rightDir))*pixel;
        vec3 rayDy=(upDir-d*dot(d,upDir))*pixel;
        c=lensScene(d,rayDx,rayDy,path);
    }
    else c=driftScene(d,path.x);
    color=vec4(clamp(c,0.,300.),T);
}
