uniform double holeTime;
uniform int dustCount;
out vec3 particleColor;
out float particleSize,particleDepth,bodyPixels,trailPixels,particleFade;
flat out vec2 trailDirection;
flat out vec3 fragmentSeed,lightDirection;
flat out int rock;

void main(){
    uint id=uint(gl_VertexID);
    vec3 h=hash3(uvec3(id,uint(seed),71));
    vec3 v=hash3(uvec3(83,id,uint(seed)));
    rock=id>=uint(dustCount)?1:0;
    float r=rock==1?11.+36.*h.x:5.2+32.*pow(h.x,1.65);
    float omega=inversesqrt(2.*r*r*r)*(rock==1?.18:.32);
    float angle=h.y*2.*PI+float(mod(holeTime*double(omega),6.283185307179586));
    float height=(h.z-.36)*(rock==1?9.:6.);
    vec3 p=vec3(r*cos(angle),height+.32*sin(2.*angle+v.z*6.),r*sin(angle));
    vec3 velocity=vec3(-r*sin(angle),.64*cos(2.*angle+v.z*6.),r*cos(angle))*omega;
    vec3 delta=p-eye;
    float z=dot(delta,forwardDir),dist=length(delta);
    gl_Position=vec4(2.,2.,2.,1.);
    gl_PointSize=1.;
    // Fade nearby specks before they cross the camera instead of popping at z=0.
    if(z<.3 || dist<.45)return;
    vec2 ndc=vec2(dot(delta,rightDir)*frame.y/frame.x,dot(delta,upDir))/(z*frame.z);
    if(any(greaterThan(abs(ndc),vec2(1.2))))return;
    float radius=rock==1?.015+.065*pow(v.x,3.):.0012+.004*v.x;
    bodyPixels=max(rock==1?1.3:.65,frame.y*radius/(z*frame.z));
    // A short shutter streak follows actual projected orbital velocity.
    vec2 transverse=vec2(dot(velocity,rightDir),dot(velocity,upDir));
    vec2 projected=vec2(dot(delta,rightDir),dot(delta,upDir));
    vec2 motion=(transverse-projected*dot(velocity,forwardDir)/z)*frame.y/(2.*frame.z*z*90.);
    trailPixels=rock==1?0.:min(9.,length(motion));
    trailDirection=length(motion)>.001?normalize(motion):vec2(1.,0.);
    particleSize=clamp(bodyPixels*2.7+trailPixels*2.,2.,rock==1?48.:28.);
    bodyPixels=min(bodyPixels,particleSize*.68);
    particleDepth=dist;
    fragmentSeed=v;
    fragmentSeed.z+=float(mod(holeTime*double(.018+v.y*.035),6.283185307179586));
    vec3 light=normalize(-p+vec3(0.,.5,0.));
    lightDirection=vec3(dot(light,rightDir),dot(light,upDir),-dot(light,forwardDir));
    particleFade=smoothstep(.45,1.5,dist)*(1.-smoothstep(80.,115.,dist));
    particleColor=mix(vec3(1.,.46,.20),vec3(.90,.80,.64),v.y)*(.08+.65*pow(v.z,3.));
    gl_Position=vec4(ndc-jitter()*2./frame.xy,0.,1.);
    gl_PointSize=particleSize;
}
