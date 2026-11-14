float4 main(uint v:SV_VertexID):SV_Position { return float4((v&1)?1:-1,(v&2)?-1:1,0.5,1); }
