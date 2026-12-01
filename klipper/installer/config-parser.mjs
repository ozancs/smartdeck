// Parse section names only: never execute macros or upload configuration.
export function parseConfigs(texts) {
  const sections=new Set(), includes=new Set();
  for(const text of texts) for(const line of text.split(/\r?\n/)) {
    const match=line.match(/^\s*\[([^\]\r\n]+)\]\s*(?:[#;].*)?$/);
    if(!match)continue;
    const name=match[1].trim();
    if(name.startsWith('include '))includes.add(name.slice(8));else sections.add(name);
  }
  const objects=[...sections].sort();
  return {objects,includes:[...includes],
    chamber:objects.filter(n=>n.startsWith('heater_generic ')),
    aux:objects.filter(n=>n.startsWith('fan_generic ')),
    light:objects.filter(n=>n.startsWith('output_pin '))};
}
