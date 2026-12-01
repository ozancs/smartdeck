import {test} from 'node:test';
import assert from 'node:assert/strict';
import {parseConfigs} from '../installer/config-parser.mjs';
test('imports exact names across files, deduplicates and reports includes',()=>{
 const r=parseConfigs(['[heater_generic chamber] # heater\n[include macros/*.cfg]\n[gcode_macro TEST]\ngcode:\n  M112','[fan_generic aux]\n[output_pin case_light]\n[heater_generic chamber]']);
 assert.deepEqual(r.chamber,['heater_generic chamber']);assert.deepEqual(r.aux,['fan_generic aux']);assert.deepEqual(r.light,['output_pin case_light']);assert.deepEqual(r.includes,['macros/*.cfg']);assert.equal(r.objects.length,4);
});
test('does not mistake comments, macro bodies or saved config comments for objects',()=>{
 const r=parseConfigs(['# [output_pin fake]\n#*# [heater_generic saved]\n[gcode_macro DISPLAY]\ngcode:\n  RESPOND MSG="[output_pin nope]"']);
 assert.deepEqual(r.objects,['gcode_macro DISPLAY']);assert.equal(r.light.length,0);
});
test('preserves non-English object names and never assumes their role',()=>{
 const r=parseConfigs(['[fan_generic Yardimci_Fan]\r\n[output_pin Kasa_Ledi_Guc]']);
 assert.deepEqual(r.aux,['fan_generic Yardimci_Fan']);assert.deepEqual(r.light,['output_pin Kasa_Ledi_Guc']);
});
