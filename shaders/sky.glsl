// Angular catalog for distant stars, evaluated on the outgoing ray after lensing.
vec3 shell(vec3 d,float scale,float flux,float density){
    vec3 p=d*scale;
    vec3 h=rand3(p);
    vec3 delta=fract(p)-(.2+.6*h);
    float radial=dot(delta,d);
    float r2=max(0.,dot(delta,delta)-sq(radial));
    float width=min(.16,scale*frame.z*1.22/max(frame.y,720.));
    float amp=exp(-abs(radial)*26./density)*smoothstep(0.,.18,min(h.x,h.y));
    float core=exp(-r2/sq(width));
    float halo=.056*exp(-r2/sq(width*3.4));
    float fade=1.-smoothstep(.14,.21,length(delta));
    return thermal(4100.+h.z*h.z*8800.)*flux*amp*fade*(core+halo);
}
vec3 sky(vec3 d){
    float lat=dot(d,normalize(vec3(-.45,.88,.04)));
    vec3 q=d*6.;
    float clouds=fractal(q+.7*soft(q*1.8).xyz,6);
    float gas=fractal(q*2.8+.68*soft(q*3.7).xyz,5);
    float band=exp(-abs(lat+.038*clouds)*6.);
    float dust=exp(-abs(lat+.078*clouds+.04*gas)*23.);
    float density=band*exp(1.8*clouds)*exp(-dust*4.*max(0.,gas+.5));
    vec3 c=vec3(.00063,.00096,.0017)+mix(vec3(.009,.013,.021),vec3(.029,.021,.016),band)*density;
    c+=shell(d,337.,.17,.16+density*.53)+shell(rot*d,177.,.68,.19+density*.41);
    c+=shell(d.zxy,81.,2.,.2+density*.24)+shell(rot*d.yzx,32.,8.,.18);
    return c;
}

// A dark planetary limb and small satellite at the edge of a system.
vec3 driftScene(vec3 d,out float depth){
    vec3 col=sky(d)*.41;
    vec3 sun=normalize(vec3(-.59,.34,-.83));
    float angle=length(d-sun);
    col+=vec3(1.,.86,.67)*(.00005/(.000002+angle*angle)+60.*exp(-sq(angle*550.)));
    depth=1e4;
    for(int i=0;i<2;i++){
        vec3 center=i==0?vec3(.1,-.53,-1.):vec3(-1.36,-.05,-.68);
        float r=i==0?.87:.089;
        vec3 o=eye-center;
        vec2 hit=sphere(o,d,r);
        if(hit.x>0.&&hit.x<depth){
            depth=hit.x;
            vec3 n=normalize(o+hit.x*d);
            float mu=sat(-dot(n,d)),light=max(0.,dot(n,sun));
            vec3 u=n;u.xy=spin(.45)*u.xy;
            u.xz=spin(.002*clockTime)*u.xz;
            float f=fractal(u*5.,7);
            float cloud=fractal(u*14.+soft(u*6.).xyz+f,7);
            vec3 base=i==0?mix(vec3(.023,.064,.122),vec3(.16,.135,.087),smoothstep(.02,.065,f)):vec3(.32,.28,.24);
            base=mix(base,vec3(.74,.77,.78),i==0?smoothstep(-.02,.6,cloud):.22*f);
            col=base*(light*1.13+.0014);
            if(i==0) col+=vec3(.12,.41,1.)*(pow(1.-mu,6.)+.055)*pow(light,.48);
        }else if(i==0 && dot(o,d)<0.){
            float h=length(cross(o,d))-r;
            col+=vec3(.21,.55,1.)*exp(-max(0.,h)*260.)*sat(dot(normalize(o-dot(o,d)*d),sun)*1.6);
        }
    }
    return col;
}
