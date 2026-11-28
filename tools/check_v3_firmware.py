"""Host execution of the V3 firmware and an independent schematic pin check.

No serial ports are opened and no device is flashed.
"""
from pathlib import Path
import hashlib
import json
import subprocess
import tempfile
import xml.etree.ElementTree as E

ROOT = Path(__file__).resolve().parents[1]
FW = ROOT / 'firmware/ble-status-poc'
PCB = ROOT / 'cad/V3_pcb/kicad/QueueCaller_Control.kicad_pcb'


def main():
    evidence=ROOT/'cad/V3_pcb/evidence/flywire_transfer'
    if not evidence.exists():evidence=ROOT/'cad/V3_pcb/evidence/simple_carrier'
    digital = json.loads((evidence/'verification.json').read_text())
    assert hashlib.sha256(PCB.read_bytes()).hexdigest() == digital['source_sha256'][str(PCB.relative_to(ROOT))], 'Rerun the PCB/netlist check first'
    nets = {n.get('name'): {p.get('ref')+'.'+p.get('pin') for p in n.findall('node')}
            for n in E.parse(evidence/'netlist.xml').findall('nets/net')}
    with tempfile.TemporaryDirectory(prefix='queuecaller-v3-tests-') as td:
        tmp = Path(td)
        def compile_run(name, sources, includes, defines=()):
            exe = tmp/name
            cmd = ['c++','-std=c++17','-Wall','-Wextra','-Werror', *defines]
            cmd += ['-I'+str(p) for p in includes]
            cmd += [str(p) for p in sources] + ['-o',str(exe)]
            subprocess.run(cmd,check=True)
            return subprocess.run([str(exe)],check=True,capture_output=True,text=True).stdout.strip()
        output = compile_run('v3', [FW/'tests/v3_host_test.cpp', FW/'main/v3/app_main.cpp'],
                             [FW/'tests/stubs',FW/'main',ROOT/'docs/validation/flywire-bench-20261123/firmware/main'],
                             ['-DCONFIG_QC_V3_PCB=1'])
        print(output)
        dump = tmp/'pins.cpp'
        dump.write_text('#include "v3/board.hpp"\n#include <cstdio>\nint main(){namespace b=queuecaller::v3;for(unsigned p:{b::red,b::green,b::blue,b::undo,b::next,b::sda,b::scl,b::buzzer}) std::printf("%u ",p);}\n')
        values = list(map(int,compile_run('pins',[dump],[FW/'main']).split()))
        pins = dict(zip(['red','green','blue','undo','next','sda','scl','buzzer'],values))
        for name, endpoint in [('red','R1.1'),('green','R2.1'),('blue','R3.1'),('undo','SW1.3'),('next','SW2.3'),('buzzer','BZ1.1')]:
            assert endpoint in nets['/GPIO'+str(pins[name])], (name,pins[name],endpoint)
        # These labels intentionally use SDA/SCL rather than GPIO net names.
        assert pins['sda']==4 and {'J2.5','J4.4'} <= nets['/GPIO4']
        assert pins['scl']==3 and {'J2.4','J4.3'} <= nets['/GPIO3']
        print('PASS: compiled V3 pins agree with current KiCad XML:',pins)
        old = ROOT/'share/flywire/firmware'
        print(compile_run('buttons',[old/'tests/local_controls_test.cpp'],[old]))
        compile_run('led',[old/'test_status_led.cpp'],[old])
        print('PASS: preserved flywire LED timing regression')
    return pins


if __name__ == '__main__': main()
