// Headless live check: same gRPC-web code path as the web page.
import { getHeight, getAccount, decodeDirectory, buildRegisterInstructionHex } from "../web/thru.js";

const INDEX = "taNl4QUVv9vuhS30TRNLXIHWXRkZWdUtFvilLcKA8XOOCw";
const HUSKY = "tagxZM0C0t4Ta4wr3H7bUM11FU7VUi2CBlltWm2uRxJ17U";

console.log("height:", await getHeight());
const acct = await getAccount(INDEX);
console.log("index slot:", acct.slot, "data bytes:", acct.data.length);
const dir = decodeDirectory(acct.data);
console.log("directory:", JSON.stringify(dir, null, 2));
const husky = dir?.profiles.find((p) => p.owner === HUSKY);
if (!husky || husky.name !== "husky" || husky.x !== "tardhus" || husky.github !== "GoJackzi") {
  throw new Error("husky profile mismatch");
}
const hex = buildRegisterInstructionHex({ name: "husky", x: "tardhus", github: "GoJackzi" });
console.log("register instr:", hex);
if (hex !== "0100000002000507086875736b7974617264687573476f4a61636b7a69") {
  throw new Error("instruction hex does not match on-chain register tx");
}
console.log("verify-live OK ✓");
