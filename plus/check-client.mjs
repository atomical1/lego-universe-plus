// Read-only workstation checks. No game, account or launcher process is started.
import { DatabaseSync } from 'node:sqlite';
import { readFileSync, realpathSync, existsSync } from 'node:fs';
import { join, resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { homedir } from 'node:os';
import assert from 'node:assert/strict';

const root = dirname(dirname(fileURLToPath(import.meta.url)));
const server = join(root, 'build', 'server');
const text = path => readFileSync(path, 'utf8');
const config = text(join(server, 'sharedconfig.ini'));
const setting = name => config.split(/\r?\n/).find(line => line.startsWith(name + '='))?.split('=')[1].trim();
const client = realpathSync(resolve(server, setting('client_location')));
const nexus = JSON.parse(text(join(process.env.XDG_DATA_HOME || homedir(), '.nlul', 'launcher.json')));
const selected = nexus.Servers.find(s => s.ServerName === nexus.SelectedServer);
assert.equal(selected?.ServerName, 'LEGO Universe Plus');
assert.equal(selected.ServerAddress, 'localhost');
assert.equal(setting('external_ip'), selected.ServerAddress);
assert.equal(realpathSync(nexus.ClientParentLocation), client);
for (const name of ['MasterServer','WorldServer','ChatServer','AuthServer'])
  assert.ok(existsSync(join(server, name + '.exe')), name);
assert.ok(existsSync(join(root, 'Nexus LU Launcher', 'Nexus-LU-Launcher.exe')));
assert.ok(existsSync(join(client, 'Client', 'legouniverse.exe')));
assert.match(text(join(client,'Client','boot.cfg')), /UGCUSE3DSERVICES=7:0(?:,|\s|$)/);
console.log('Nexus profile and Darkflame share the local client and address.');

const catalog = new Set(text(join(client,'versions','trunk.txt')).split(/\r?\n/)
  .map(line => line.split(',')[0].toLowerCase().replaceAll('\\','/')));
const db = new DatabaseSync(join(server,'resServer','CDServer.sqlite'),{readOnly:true});
try {
  assert.ok(db.prepare('SELECT 1 FROM Release_Version WHERE ReleaseVersion=?').get('1.10.64'));
  for (const id of [1000,1100,1200]) {
    const {zoneName} = db.prepare('SELECT zoneName FROM ZoneTable WHERE zoneID=?').get(id);
    assert.ok(catalog.has('client/res/maps/' + zoneName.toLowerCase()), zoneName);
    console.log(id,zoneName);
  }
  for (const [level, score] of [[10,2170],[15,6420],[30,40870],[45,124370]])
    assert.equal(db.prepare('SELECT requiredUScore FROM LevelProgressionLookup WHERE id=?').get(level).requiredUScore,score);
  const req = db.prepare('SELECT reqPrecondition FROM ComponentsRegistry c JOIN ItemComponent i ON c.component_id=i.id WHERE c.id=? AND c.component_type=11');
  for (const [id, expected] of [[8,'214;87;39'],[9,'224;88;39'],[3,'214;81;37'],[4,'224;82;37']]) {
    const set = db.prepare('SELECT itemIDs FROM ItemSets WHERE setID=?').get(id);
    const core = set.itemIDs.split(',').slice(0,6).map(Number);
    assert.equal(core.length,6);
    for (const lot of core) assert.equal(req.get(lot).reqPrecondition,expected,'LOT ' + lot);
    console.log('Set', id, 'core items', core.join(', '), 'requirements', expected);
  }
} finally { db.close(); }
