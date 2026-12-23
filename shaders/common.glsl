layout(binding=0) uniform sampler3D field;
uniform vec3 eye,forwardDir,rightDir,upDir,frame;
uniform vec3 hostCenter,solarEye;
uniform float reveal;
uniform vec3 diskEye;
uniform float diskScale,diskVisibility;
uniform int scene,quality,iteration,seed,morph,stellar;
uniform float clockTime;
uniform int lightFlight;
const float PI=3.14159265;
float sq(float x){return x*x;}
float sat(float x){return clamp(x,0.,1.);}
float len2(vec3 p){return dot(p,p);}
mat2 spin(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
vec3 hash3(uvec3 v){
    v=v*1664525u+1013904223u;
    v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;
    v^=v>>16u;
    v.x+=v.y*v.z;v.y+=v.z*v.x;v.z+=v.x*v.y;
    return vec3(v)/4294967296.;
}
vec3 rand3(vec3 p){return hash3(uvec3(ivec3(floor(p)))+uint(seed));}
vec2 jitter(){
    return iteration==0?vec2(0):fract(.5+float(iteration)*vec2(.754877666,.569840291))-.5;
}
vec4 noise4(vec3 p){return textureLod(field,(p+.5)/128.,0.)*2.-1.;}
vec4 soft(vec3 p){
    vec3 f=fract(p);
    return noise4(floor(p)+f*f*(3.-2.*f));
}
const mat3 rot=mat3(0.,-.80,-.60,.80,.36,-.48,.60,-.48,.64);
float fractal(vec3 p,int oct){
    float a=.76,v=0.;
    for(int i=0;i<oct;i++){
        v+=soft(p).r*a;
        p=rot*p*2.07+17.8;
        a*=.53;
    }
    return v;
}
vec2 sphere(vec3 o,vec3 d,float radius){
    float b=dot(o,d),s=b*b-dot(o,o)+radius*radius;
    return s<0.?vec2(-1.):vec2(-b-sqrt(s),-b+sqrt(s));
}
vec2 volumeRange(vec3 d,bool disk){
    vec3 origin=disk?diskEye:eye;
    float r=disk?1.58:7.6;
    // At the outer camera position the cloud is only a few pixels across.
    float discriminant=r*r-len2(cross(origin,d));
    if(discriminant<=0.)return vec2(0.);
    vec2 hit=-dot(origin,d)+vec2(-1.,1.)*sqrt(discriminant);
    if(disk && abs(d.y)>.001){
        float height=morph==1?.91:.245;
        hit.x=max(hit.x,-origin.y/d.y-height/abs(d.y));
        hit.y=min(hit.y,-origin.y/d.y+height/abs(d.y));
    }
    float start=max(hit.x,0.);
    return vec2(start,max(0.,hit.y-start));
}
float transmissionAt(vec4 path,vec2 bounds,float distanceAlongRay){
    float s=4.*sat((distanceAlongRay-bounds.x)/max(bounds.y,.0001));
    int k=min(3,int(s));
    return mix(vec4(1.,path.xyz)[k],path[k],s-float(k));
}
// Three samples of Planck's law, normalized at 6500 K.
vec3 thermal(float kelvin){
    vec3 x=vec3(22135.,26160.,31973.);
    vec3 b=(exp(x/6500.)-1.)/(exp(x/kelvin)-1.);
    return b/max(b.r,max(b.g,b.b));
}
float armAngle(float r){
    float u=morph==2?max(.0,r-.22):r;
    return 3.74*log(1.+7.5*u)+.84;
}
float warp(vec2 xz){return .065*xz.x*xz.y+.012*sin(6.*xz.y)*xz.x;}
vec3 beacon[4]=vec3[4](hostCenter,vec3(-1.25,.02,-.68),vec3(.63,.04,-2.11),vec3(-.44,-.38,-4.3));
float hostTemperature(){return stellar==0?4300.:stellar==1?3050.:11800.;}
float resolvedFraction(){
    float radiusPixels=frame.y/(2.*frame.z*length(solarEye));
    return smoothstep(1.2,3.8,radiusPixels);
}
