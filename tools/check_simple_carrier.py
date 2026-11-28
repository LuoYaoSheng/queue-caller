"""Verify the simple development carrier and its assembly/BOM invariants."""
from pathlib import Path
import hashlib,json,subprocess,sys
import xml.etree.ElementTree as E
ROOT=Path(__file__).resolve().parents[1];K=ROOT/'cad/V3_pcb/kicad';O=ROOT/'cad/V3_pcb/evidence/simple_carrier'
CLI='/Users/luoyaosheng/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli'
KPY='/Users/luoyaosheng/Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/3.9/bin/python3'

def native():
 import pcbnew as p
 b=p.LoadBoard(str(K/'QueueCaller_Control.kicad_pcb'));fps={f.GetReference():f for f in b.GetFootprints()}
 r=json.loads((O/'change_receipt.json').read_text());removed=set(r['removed']);merge=r['merge'];xy=lambda v:[round(p.ToMM(v.x),6),round(p.ToMM(v.y),6)]
 assert not removed&set(fps)
 for ref,oldpads in r['baseline']['pads'].items():
  if ref in removed:continue
  actual=sorted((a.GetNumber(),a.GetNetname(),xy(a.GetPosition())) for a in fps[ref].Pads())
  expect=sorted((a['pin'],'/'+merge.get(a['net'][1:],a['net'][1:]) if a['net'].startswith('/') else a['net'],a['xy']) for a in oldpads)
  assert actual==expect,(ref,actual,expect)
 gnd=sorted(xy(t.GetPosition()) for t in b.GetTracks() if isinstance(t,p.PCB_VIA) and t.GetNetname()=='/GND')
 assert gnd==sorted(r['baseline']['gnd_vias'])
 for ref in ['R1','R2','R3']:assert fps[ref].GetValue()=='330' and fps[ref].GetField('MPN').GetText()=='RC0805FR-07330RL'
 purchased=[f for ref,f in fps.items() if not ref.startswith(('H','TP'))];assert len(purchased)==22
 n={}
 for f in fps.values():
  for a in f.Pads():n.setdefault(a.GetNetname(),set()).add(f.GetReference()+'.'+a.GetNumber())
 assert n['/GPIO0']=={'J2.1','R1.1'}
 assert n['/GPIO1']=={'J2.2','R2.1'}
 assert n['/GPIO3']=={'J2.4','R3.1'}
 assert n['/GPIO4']=={'J2.5','SW1.3','SW1.4','R7.2'}
 assert n['/GPIO5']=={'J1.8','SW2.3','SW2.4','R10.2'}
 assert n['/SCL_H']=={'Q2.3','J4.3'} and n['/SDA_H']=={'Q1.3','J4.4'}
 assert {'J2.8','J4.1','C3.1'}<=n['/MAIN_5V']
 assert {'J2.6','BZ1.1','D2.1','C9.1'}<=n['/LOGIC_3V3']
 assert {'J2.7','J4.2','D1.2','Q3.1'}<=n['/GND']
 beforeparts=[ref for ref in r['baseline']['pads'] if not ref.startswith(('H','TP'))]
 beforepads=sum(len(r['baseline']['pads'][ref]) for ref in beforeparts);afterpads=sum(len(list(f.Pads())) for f in purchased)
 result={'status':'PASS_DEVELOPMENT_CARRIER','board_parts_before':len(beforeparts),'board_parts_after':len(purchased),
 'physical_component_pads_before':beforepads,'physical_component_pads_after':afterpads,'pads_removed':beforepads-afterpads,
 'gnd_vias_preserved':len(gnd),'remaining_component_positions_and_pin_maps':'PASS',
 'display_external_conductors_before':5,'display_external_conductors_after':4,
 'display_existing_pullups':'REQUIRED: photo evidence only; measure module R1/R2 and bus voltage before use',
 'first_sample_checks':['RGB low-current brightness','module 3V3 under WiFi + RGB + buzzer load and temperature','display pullups/high-level/timing','debounced button events','native USB plug/strain relief fit'],
 'nets':{k:sorted(v) for k,v in n.items()},'physical':'NOT_RUN'}
 (O/'design_checks.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n');print(json.dumps({k:result[k] for k in ['status','board_parts_before','board_parts_after','pads_removed','gnd_vias_preserved']},ensure_ascii=False))

def main():
 pro=json.loads((K/'QueueCaller_Control.kicad_pro').read_text())
 assert not pro['board']['design_settings']['drc_exclusions'] and not pro['erc']['erc_exclusions']
 for name,args,src in [('ERC',['sch','erc'],'sch'),('DRC',['pcb','drc','--schematic-parity'],'pcb')]:
  r=subprocess.run([CLI,*args,'--exit-code-violations','--format','json','--output',str(O/(name+'.json')),str(K/('QueueCaller_Control.kicad_'+src))],capture_output=True,text=True)
  (O/(name+'.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,(name,r.stdout[-800:])
  d=json.loads((O/(name+'.json')).read_text());assert not d.get('violations') and not d.get('unconnected_items') and not d.get('schematic_parity')
  assert all(not s['violations'] for s in d.get('sheets',[]))
 r=subprocess.run([CLI,'sch','export','netlist','--format','kicadxml','--output',str(O/'netlist.xml'),str(K/'QueueCaller_Control.kicad_sch')],capture_output=True,text=True);assert r.returncode==0,r.stdout
 subprocess.run([KPY,__file__,'native'],check=True)
 board=json.loads((O/'design_checks.json').read_text());xml=E.parse(O/'netlist.xml');nets={n.get('name'):sorted({a.get('ref')+'.'+a.get('pin') for a in n.findall('node')}) for n in xml.findall('nets/net')}
 for n,pins in nets.items():
  if n.startswith('unconnected-'):continue
  assert pins==board['nets'].get(n),(n,pins,board['nets'].get(n))
 result={'status':'PASS_SIMPLE_CARRIER_DIGITAL','ERC':0,'DRC':0,'unconnected':0,'schematic_parity':0,
  'independent_xml_to_board_pin_net_comparison':'PASS','no_added_exclusions':True,'physical':'NOT_RUN',
  'source_sha256':{str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in [K/'QueueCaller_Control.kicad_pcb',K/'QueueCaller_Control.kicad_sch',K/'Control.kicad_sym',K/'QueueCaller_Control.kicad_pro']}}
 (O/'verification.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))

if __name__=='__main__':
 if (ROOT/'cad/V3_pcb/evidence/flywire_transfer/change_receipt.json').exists():
  import check_v3_flywire_transfer as current
  current.native() if len(sys.argv)>1 else current.main()
 else:native() if len(sys.argv)>1 else main()
