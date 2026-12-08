"""MindControl high-detail defaults. Only pass parameters advertised by the installed API."""
import json

def quality_params(parameters):
    if isinstance(parameters, list):
        parameters = {p["parameter_name"]: p for p in parameters}
    result = {}
    settings = [
        (("octree_resolution", "geometry_resolution"), 512, True),
        (("steps", "num_inference_steps", "inference_steps"), 50, True),
        (("guidance_scale", "guidance"), 6.0, True),
        (("texture_resolution", "texture_size"), 1024, False),
    ]
    for aliases, target, required in settings:
        key = next((k for k in aliases if k in parameters), None)
        if key is None and aliases[0] == "octree_resolution":
            found = [k for k,p in parameters.items() if "octree" in str(p.get("label","")).lower() and "resolution" in str(p.get("label","")).lower()]
            if len(found) == 1:
                key = found[0]
        if key is None:
            if required:
                raise RuntimeError("Quality parameter not exposed: " + aliases[0])
            print("QUALITY NOTE: texture resolution not exposed; retaining native texture size", flush=True)
            continue
        p = parameters[key]
        schema = p.get("type", p)
        if not isinstance(schema, dict):
            schema = p
        choices = schema.get("enum")
        value = str(target) if choices and str(target) in choices and target not in choices else target
        if choices and value not in choices:
            raise RuntimeError("Unsupported requested quality value: " + key)
        if isinstance(value, (int, float)) and (value < schema.get("minimum", value) or value > schema.get("maximum", value)):
            raise RuntimeError("Quality value outside server range: " + key)
        result[key] = value
    print("MINDCONTROL QUALITY REQUEST " + json.dumps(result), flush=True)
    return result

def rest_quality(api_schema):
    schema = api_schema["paths"]["/generate"]["post"]["requestBody"]["content"]["application/json"]["schema"]
    if "$ref" in schema:
        schema = api_schema["components"]["schemas"][schema["$ref"].rsplit("/",1)[-1]]
    return quality_params(schema.get("properties", {}))
