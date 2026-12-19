"""Build the campaign-only world shader. Run with UnrealEditor-Cmd -run=pythonscript."""
import unreal as u

folder, name = "/Game/UI/Title/Solaris", "M_CampaignWorld"
path = folder + "/" + name
mel = u.MaterialEditingLibrary
mat = u.EditorAssetLibrary.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else (
    u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew()))
assert mat
mel.delete_all_material_expressions(mat)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_OPAQUE)
mat.set_editor_property("two_sided", False)
custom = mel.create_material_expression(mat, u.MaterialExpressionCustom, -250, 0)
custom.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property("description", "Solaris | continental crust, ocean and convective weather")
ports = []
nodes = {}
for key, cls in (("SurfaceN",u.MaterialExpressionVertexNormalWS),
                 ("ToEye",u.MaterialExpressionCameraVectorWS),
                 ("AtlasIndex",u.MaterialExpressionScalarParameter)):
    port = u.CustomInput()
    port.set_editor_property("input_name", key)
    ports.append(port)
    nodes[key] = mel.create_material_expression(mat, cls, -680, -380 + 180*len(ports))
nodes["AtlasIndex"].set_editor_property("parameter_name", "AtlasIndex")
custom.set_editor_property("inputs", ports)

custom.set_editor_property("code", r"""
// Seamless object-size-independent density in three dimensions. Four simplex
// corners per octave, no texture fetches, no world-position / LWC conversions.
struct OVWorldNoise
{
    float3 gradient(float3 k)
    {
        k = frac(k * float3(.1031,.11369,.13787));
        k += dot(k, k.yxz+19.19);
        return frac((k.xxy+k.yzz)*k.zyx)*2.-1.;
    }
    float simplex(float3 p)
    {
        float3 i = floor(p+dot(p,float3(.33333333,.33333333,.33333333)));
        float3 a = p-i+dot(i,float3(.16666667,.16666667,.16666667));
        float3 order = step(a.yzx,a);
        float3 i1 = min(order,1.-order.zxy);
        float3 i2 = max(order,1.-order.zxy);
        float3 b = a-i1+.16666667;
        float3 c = a-i2+.33333333;
        float3 d = a-.5;
        float4 w = saturate(.6-float4(dot(a,a),dot(b,b),dot(c,c),dot(d,d)));
        float4 m = float4(dot(gradient(i),a),dot(gradient(i+i1),b),
                          dot(gradient(i+i2),c),dot(gradient(i+1.),d));
        w *= w;
        return 29.*dot(w*w,m);
    }
    float strata(float3 p)
    {
        float sum = 0.;
        float amp = .58;
        [unroll] for (int j=0; j<6; ++j)
        {
            sum += amp*simplex(p);
            p = p.zxy*2.137+float3(8.4,1.1,5.6);
            amp *= .54;
        }
        return sum;
    }
};
OVWorldNoise f;
float3 n=normalize(SurfaceN), v=normalize(ToEye);
float3 key=normalize(float3(-.29,-.77,.57));
float ndl=dot(n,key), ndv=saturate(dot(n,v));
float day=smoothstep(-.055,.135,ndl);
float3 p=n+float3(AtlasIndex*3.791, 12.71, -.812);
float3 sea=float3(.004,.029,.072);
float3 rock=float3(.078,.129,.108);
float3 air=float3(.098,.43,.79);
if (AtlasIndex>.5) { sea=float3(.009,.033,.109); rock=float3(.145,.212,.313); air=float3(.15,.32,.93); }
if (AtlasIndex>1.5) { sea=float3(.05,.015,.009); rock=float3(.28,.117,.052); air=float3(.94,.31,.09); }
if (AtlasIndex>2.5) { sea=float3(.022,.017,.084); rock=float3(.142,.081,.242); air=float3(.52,.24,.91); }
if (AtlasIndex>3.5) { sea=float3(.008,.055,.062); rock=float3(.067,.215,.181); air=float3(.094,.80,.66); }
if (AtlasIndex>4.5) { sea=float3(.036,.008,.012); rock=float3(.234,.035,.019); air=float3(1.,.14,.043); }

float fold=f.simplex(p*3.6);
float3 crust=p*3.7+float3(fold*.35,fold*.52,0.);
float h=f.strata(crust);
float micro=f.simplex(p*221.);
float ridge=abs(f.simplex(crust*15.)+.21*micro);
float altitude=h+.022*ridge+.009*micro-.027;
float land=smoothstep(-.006,.008,altitude);
float shore=1.-smoothstep(.005,.060,abs(altitude));
float snow=smoothstep(.21,.35,altitude+.08*ridge+abs(n.z)*.026);
float3 continents=rock*(.36+ridge*1.50+.32*fold)+float3(.077,.057,.029)*shore;
continents=lerp(continents,float3(.32,.33,.34),snow*.8);
float3 terrain=lerp(sea*(.58+.5*fold+.9*shore),continents,land);
float sunGlint=pow(saturate(dot(reflect(-key,n),v)),81.)*(1.-land);
terrain+=float3(.27,.30,.29)*sunGlint;

// Curl the high deck around several vortices; bright filaments cap the crests.
float3 q=p*5.3;
float3 curl=float3(f.simplex(q+4.1),f.simplex(q.zxy-3.2),fold);
float haze=f.strata(q*float3(1.35,1.25,2.3)+curl*.78+17.);
float vapour=f.simplex(q*13.+curl*4.6);
float clouds=smoothstep(.026,.235,haze+.049*vapour+.015*micro);
float brightness=saturate(.72+.32*vapour+.17*micro+.29*haze);
float3 surface=lerp(terrain,float3(.38,.405,.43)*brightness,clouds*.95);
float3 lit=surface*(.012+day*sqrt(saturate(ndl))*.86);
float rim=1.-ndv;
float twilight=smoothstep(-.35,.48,ndl);
float3 light=lit + air*((.001+.044*day)*rim + pow(rim,4.6)*(.009+.57*twilight));
float town=f.simplex(p*123.)*.42 + micro*.85 + f.simplex(p*39.)*.42;
float lights=smoothstep(.41,.70,town)*land*(.1+.90*shore)*(1.-day)*(1.-clouds);
light+=float3(.42,.164,.049)*lights;
return max(light,float3(.00024,.00043,.00084));
""")
for key, node in nodes.items():
    assert mel.connect_material_expressions(node,"",custom,key)
assert mel.connect_material_property(custom, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
u.log("SOLARIS_WORLD_OK "+path)
