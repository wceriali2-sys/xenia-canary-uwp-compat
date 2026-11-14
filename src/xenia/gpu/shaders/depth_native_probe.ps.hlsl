struct O { float4 color:SV_Target0; float depth:SV_Depth; }; O main() { O o; o.color=float4(1,0,1,1); o.depth=0.5; return o; }
