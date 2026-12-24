#!/usr/bin/env python3
"""Gera raster_fits.h dos logs de uma rodada com fits_collect.txt ao lado do .xex (linhas "fit <hash> <p0> <i> <seam>").
uso: make_fits.py saida.h reg.log [reg.log ...]     So numeros medidos (assinatura da linha -> periodo): nada da ROM."""
import sys,re
d={}
for f in sys.argv[2:]:
    for l in open(f,errors='replace'):
        m=re.search(r'\bfit ([0-9A-F]{16}) (\d+) (\d+) (\d)\b',l)
        if m:
            k=m[1]; v=tuple(map(int,m.groups()[1:]))
            assert d.setdefault(k,v)==v,(k,d[k],v)
with open(sys.argv[1],'w',newline='\n') as o:
    o.write('/* gerado por tools/fits/make_fits.py: %d linhas */\nstatic const RasterFitRec k_raster_fits[] = {\n'%len(d))
    for k in sorted(d): o.write('    { 0x%sull, %d, %d, %d },\n'%((k,)+d[k]))
    o.write('};\n')
print(len(d),'linhas')
