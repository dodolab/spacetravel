layout(binding=2) uniform sampler2D paths;
in vec3 particleColor;
in float particleSize,particleDepth,bodyPixels,trailPixels,particleFade;
flat in vec2 trailDirection;
flat in vec3 fragmentSeed,lightDirection;
flat in int rock;
out vec4 color;

void main(){
    // The geodesic pass records the first disk/horizon distance. Sampling here
    // clips the whole sprite at silhouettes instead of testing just its center.
    float foreground=textureLod(paths,gl_FragCoord.xy/frame.xy,0.).x;
    if(particleDepth>=foreground)discard;
    vec2 q=(vec2(gl_PointCoord.x,1.-gl_PointCoord.y)-.5)*particleSize;
    if(rock==0){
        vec2 p=vec2(dot(q,trailDirection),dot(q,vec2(-trailDirection.y,trailDirection.x)));
        p.x=max(0.,abs(p.x)-trailPixels*.5);
        float sigma=max(.48,bodyPixels*.45);
        float core=exp(-dot(p,p)/(sigma*sigma));
        float halo=.06*exp(-dot(p,p)/(sigma*sigma*6.));
        float alpha=(core*.8+halo)*(1.-smoothstep(.38,.5,length(q)/particleSize));
        if(alpha<.005)discard;
        color=vec4(particleColor,alpha*particleFade);
    }else{
        vec2 p=spin(fragmentSeed.z)*q/(bodyPixels*.5);
        p*=vec2(.86,1.15);
        float a=atan(p.y,p.x);
        float edge=.80+.10*sin(a*3.+fragmentSeed.x*19.)+.07*sin(a*5.+fragmentSeed.y*17.);
        float outline=length(p)-edge;
        float alpha=1.-smoothstep(-fwidth(outline),fwidth(outline),outline);
        if(alpha<.01)discard;
        vec3 n=normalize(vec3(p,sqrt(max(.015,1.-dot(p,p)))));
        vec3 light=lightDirection;
        light.xy=spin(fragmentSeed.z)*light.xy;
        float diffuse=max(0.,dot(n,light));
        float facets=.62+.38*floor((n.x+n.y*.7+2.)*5.)/18.;
        vec3 stone=mix(vec3(.065,.055,.049),vec3(.22,.16,.10),fragmentSeed.y);
        vec3 lit=stone*(.22+diffuse*2.3)*facets;
        lit+=vec3(.46,.19,.055)*pow(max(0.,dot(n,light)),4.)*(.25+.75*fragmentSeed.x);
        color=vec4(lit,alpha*particleFade);
    }
}
