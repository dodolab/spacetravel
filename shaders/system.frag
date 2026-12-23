// Positions in local equatorial radii. Each map has its own resolution and mip chain.
layout(binding=6) uniform sampler2D albedo[8];
layout(binding=14) uniform sampler2D cloudMap;
layout(binding=15) uniform sampler2D cityMap;
uniform int worldCount;
uniform float epochs[8];
uniform float spins[8];
uniform vec3 offsets[8],materials[8],suns[8];
layout(location=0) out vec4 color;
layout(location=1) out vec4 path;
const int Mercury=1, Venus=2, Earth=3, Moon=4, Mars=5, Phobos=6, Deimos=7,
    Ceres=8, Jupiter=9, Io=10, Europa=11, Ganymede=12, Callisto=13, Saturn=14,
    Enceladus=15, Rhea=16, Titan=17, Uranus=18, Miranda=19, Neptune=20,
    Triton=21, Charon=22, Pluto=23;

float lanes(float r,int id){
    if(id==Uranus){
        float a=abs(r-1.99);
        return .28*exp(-a*290.)+.11*exp(-abs(r-1.87)*350.)+.06*exp(-abs(r-1.78)*180.);
    }
    if(r<1.205||r>2.31)return 0.;
    float bands=fractal(vec3(41.*r,1.,9.),6);
    float a=.16+.7*smoothstep(1.50,1.54,r)-.22*smoothstep(2.,2.08,r);
    a*=1.-.96*smoothstep(1.94,1.96,r)*(1.-smoothstep(2.012,2.024,r));
    a*=1.-.93*exp(-sq((r-2.218)*190.));
    return clamp(a*(.93+.32*bands+.17*noise4(vec3(r*721.,0.,0.)).b),0.,.98);
}
vec3 atmosphere(int id){
    if(id==Earth)return vec3(.09,.33,.91);
    if(id==Mars)return vec3(.28,.13,.061);
    if(id==Venus)return vec3(.93,.63,.32);
    if(id==Titan)return vec3(.69,.31,.104);
    if(id==Pluto)return vec3(.066,.19,.38);
    if(id==Uranus||id==Neptune)return vec3(.056,.24,.43);
    if(id==Jupiter||id==Saturn)return vec3(.19,.14,.095);
    return vec3(0.);
}
// Integrate the visible part of a density shell. The tangent ray sees a much
// longer path than the nadir; a soft planetary shadow reddens the terminator.
vec3 haze(vec3 c,vec3 closest,vec3 d,float start,float end,vec3 sun,int id){
    vec3 scatter=atmosphere(id);
    if(scatter.r==0.)return c;
    float H=id==Titan?.013:id==Pluto?.009:id==Earth?.0032:.0027;
    float chord=sq(1.+6.*H)-len2(closest);
    if(chord<=0.)return c;
    float a=max(-sqrt(chord),start),b=min(end,sqrt(chord));
    int N=quality==0?5:quality==1?10:18;
    float ds=(b-a)/float(N);
    vec3 sum=vec3(0.),transmission=vec3(1.);
    vec3 extinction=(id==Titan?.27:.065)*(.28+scatter);
    for(int k=0;k<N;k++){
        vec3 p=closest+d*(a+ds*(float(k)+.5));
        float h=max(0.,length(p)-1.);
        float density=exp(-h/H)*ds/H;
        float m=dot(p,sun);
        float lit=smoothstep(-.13,.22,m+sqrt(2.*h));
        vec3 sunset=mix(vec3(1.,.27,.05),vec3(1.),smoothstep(-.06,.19,m));
        vec3 through=exp(-density*extinction);
        sum+=transmission*(1.-through)*lit*sunset;
        transmission*=through;
    }
    return c*transmission+scatter*sum*(.64+.3*sq(dot(sun,d)));
}
float impacts(vec3 p,vec3 sun){
    vec3 cell=floor(p);
    float height=0.;
    for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++){
        vec3 q=cell+vec3(x,y,z);
        vec3 h=rand3(q);
        vec3 offset=p-(q+h);
        float r=length(offset)/(.07+.37*h.y*h.y);
        if(r<1.3){
            float flank=dot(normalize(offset),sun);
            height+=.47*flank*exp(-sq((r-.79)*4.))-.17*exp(-r*r*2.)
                    +(.16-.26*flank)*exp(-sq((r-1.)*13.));
        }
    }
    return height;
}
vec3 rock(int id,vec3 a,vec3 p,float detail,float coverage,vec3 sun){
    float f=fractal(p*8.,6);
    float grit=fractal(p*217.,4)*detail;
    if(id==Io){
        a=mix(a,vec3(dot(a,vec3(.32,.59,.09))),.34)*vec3(.94,.91,.74);
        float sulphur=fractal(p*59.+soft(p*32.).xyz*1.8,5);
        a*=exp(vec3(.16,.22,.36)*sulphur);
        a*=1.-.53*smoothstep(.86,1.24,sulphur+.34*grit);
    }
    if(id==Moon||id==Mercury)a*=1.48;
    if(id==Phobos||id==Deimos)a*=vec3(.86,.71,.61);
    if(id==Europa)a*=vec3(.95,.81,.66);
    if(id==Ganymede||id==Callisto)a*=vec3(1.12,.99,.88);
    if(id==Enceladus)a*=vec3(.76,.87,.98);
    if(id==Ceres)a*=vec3(1.13,1.08,1.04);
    if(id==Pluto||id==Triton||id==Miranda||id==Charon){
        vec3 ice=vec3(.34,.3,.26)*exp(.39*f+.12*grit);
        if(id==Triton)ice*=vec3(1.36,1.4,1.49);
        if(id==Miranda)ice*=vec3(.81,.88,.95);
        if(id==Charon)ice*=mix(vec3(1.),vec3(.44,.19,.11),smoothstep(.58,.91,p.y+f*.18));
        if(id==Pluto)ice*=vec3(.48,.47,.51)*exp(f*.9);
        if(coverage<.99)ice*=exp(impacts(p*6.,sun)+impacts(p*38.,sun)*.82);
        a=mix(ice,a,smoothstep(.025,.95,coverage));
    }
    return a*exp(.105*f+.16*grit);
}
vec3 shade(int k,int id,vec3 n,vec3 p,vec3 sun,vec3 d,float footprint){
    float mu=sat(-dot(n,d)),nl=dot(n,sun);
    float motion=id==Earth?.018:id==Jupiter||id==Saturn?.029:.003;
    float spinAngle=materials[k].z+(lightFlight!=0?spins[k]*clockTime:motion*(clockTime-epochs[k]));
    p.xz=spin(spinAngle)*p.xz;
    vec2 uv=vec2(.5+atan(p.x,p.z)/(2.*PI),.5-asin(clamp(p.y,-1.,1.))/PI);
    bool mapped=id!=Charon&&id!=Titan;
    float lod=mapped?log2(max(.001,footprint*float(textureSize(albedo[k],0).y)/PI/(.18+.82*mu))):0.;
    float detail=1.-smoothstep(.001,.008,footprint);
    vec4 texel=mapped?textureLod(albedo[k],uv,lod):vec4(0.);
    vec3 a=texel.rgb;
    vec3 emission=vec3(0.);
    float light=max(nl,0.);
    if(id==Earth){
        vec2 cloudUV=uv+vec2((lightFlight!=0?.00000002:.00035)*clockTime,0.);
        float cloud=pow(textureLod(cloudMap,cloudUV,lod).r,.58);
        float shadow=textureLod(cloudMap,cloudUV+vec2(.002,.0007),lod).r;
        float water=smoothstep(.005,.04,a.b-a.r);
        float glint=pow(sat(dot(reflect(d,n),sun)),145.);
        a*=1.-.51*shadow;
        a+=water*glint*vec3(1.2,.99,.74);
        a=mix(a,vec3(.95),cloud);
        emission=textureLod(cityMap,uv,lod).rgb*(1.-smoothstep(-.23,.01,nl))*(1.-.73*cloud)*.63;
    }else if(id==Titan||id==Venus||id==Jupiter||id==Saturn||id==Neptune||id==Uranus){
        vec3 wind=p*vec3(11.,93.,11.);
        float belts=fractal(wind+soft(p*14.).xyz*1.2,5);
        if(id==Titan){
            a=mix(vec3(.62,.29,.081),vec3(.25,.098,.046),smoothstep(.24,.91,p.y));
            a*=1.+.054*belts+.083*fractal(p*5.,5);
        }else if(id==Venus)a=a*vec3(1.,.91,.75);
        else a*=exp(belts*(id==Jupiter?.11:.045));
        if(id==Neptune)a=mix(a,vec3(.17,.36,.54),.28);
        if(id==Saturn||id==Uranus){
            float t=-n.y/sun.y;
            if(t>0.)light*=1.-lanes(length(n.xz+t*sun.xz),id)*.94;
        }
    }else{
        vec3 localSun=sun;
        localSun.xz=spin(spinAngle)*localSun.xz;
        a=rock(id,a,p,detail,texel.a,localSun);
        // Rough regolith has a shallower falloff towards the limb than clouds.
        light=mix(light,light/max(.1,mu+light),.44);
    }
    return a*(light*.98+(lightFlight!=0?.0075:.0015))+emission;
}
vec3 world(int k,vec3 d,vec3 c){
    int id=int(materials[k].x);
    vec3 o=offsets[k],sun=suns[k];
    mat2 pole=spin(materials[k].y);
    o.xy=pole*o.xy;d.xy=pole*d.xy;sun.xy=pole*sun.xy;
    vec3 axes=vec3(1.);
    if(id==Jupiter)axes.y=.935;
    if(id==Saturn)axes.y=.902;
    if(id==Uranus||id==Neptune)axes.y=.978;
    if(id==Ceres)axes.y=.925;
    if(id==Phobos||id==Deimos)axes=vec3(1.21,.81,.93);
    vec3 ray=normalize(d/axes),origin=o/axes;
    float start=dot(origin,ray);
    vec3 closest=cross(ray,cross(origin,ray));
    float b2=len2(closest);
    if(start>=0.||b2>6.7)return c;
    float end=1.e9;
    if(b2<1.){
        end=-sqrt(1.-b2);
        vec3 p=closest+end*ray;
        float footprint=2.*frame.z*(end-start)/frame.y;
        c=shade(k,id,normalize(p/axes),p,sun,d,footprint);
    }
    c=haze(c,closest,ray,start,end,sun,id);
    if((id==Saturn||id==Uranus)&&abs(d.y)>.00001){
        float t=-o.y/d.y;
        if(t>0.&&t*length(d/axes)<end-start){
            vec3 p=o+d*t;
            float opacity=lanes(length(p),id)*smoothstep(.001,.025,abs(d.y));
            float shadow=dot(p,sun)<0.?smoothstep(.94,1.02,length(cross(p,sun))):1.;
            vec3 ring=mix(vec3(.25,.208,.163),vec3(.73,.64,.54),opacity);
            ring*=shadow*(.17+.67*abs(sun.y))+.01;
            c=mix(c,ring,1.-pow(1.-opacity,.62/max(.15,abs(d.y))));
        }
    }
    return c;
}
void main(){
    vec2 uv=(gl_FragCoord.xy+jitter()-.5*frame.xy)*2.*frame.z/frame.y;
    vec3 d=normalize(forwardDir+uv.x*rightDir+uv.y*upDir);
    float distance=length(solarEye);
    float separation=length(d+normalize(solarEye));
    bool eclipsed=false;
    vec3 c=solarRadiance(d,eclipsed)*min(60.,1.+.003*sq(max(0.,distance-8.)));
    if(!eclipsed)c+=sky(d)*mix(.009,.115,smoothstep(4.,38.,distance));
    c+=vec3(1.,.88,.68)*smoothstep(8.,110.,distance)*(.000014/(.000001+sq(separation))+19.*exp(-sq(separation*510.)));
    for(int k=0;k<worldCount;k++)c=world(k,d,c);
    path=vec4(0.);
    color=vec4(clamp(c,0.,300.),1.);
}
