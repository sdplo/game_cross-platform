const canvas = document.getElementById("screen");
const context = canvas.getContext("2d", { alpha: false });
const statusMessage = document.getElementById("status");
const controls = document.querySelectorAll("button[data-key]");
const palette = [
  "#000000", "#0000aa", "#00aa00", "#00aaaa",
  "#aa0000", "#aa00aa", "#aa5500", "#aaaaaa",
  "#555555", "#5555ff", "#55ff55", "#55ffff",
  "#ff5555", "#ff55ff", "#ffff55", "#ffffff"
];
const keyCodes = new Map([
  ["ArrowUp", 1], ["w", 1], ["ArrowDown", 2], ["s", 2],
  ["ArrowLeft", 3], ["a", 3], ["ArrowRight", 4], ["d", 4],
  ["Enter", 5], [" ", 5], ["r", 6]
]);

context.font = "14px monospace";
context.textBaseline = "alphabetic";

function enqueue(key) {
  if (typeof Module._web_enqueue_key === "function") {
    Module._web_enqueue_key(key);
  }
}

var Module = {
  onRuntimeInitialized() {
    statusMessage.hidden = true;
    for (const button of controls) button.disabled = false;
  },

  reportError(message) {
    statusMessage.textContent = message;
    statusMessage.hidden = false;
    for (const button of controls) button.disabled = true;
  },

  onAbort() {
    Module.reportError("Could not start the WebAssembly game.");
  },

  drawFrame(cells) {
    for (let y = 0; y < 25; y++) {
      for (let x = 0; x < 80; x++) {
        const i = 2 * (y * 80 + x);
        const attr = cells[i + 1];
        context.fillStyle = palette[(attr >> 4) & 7];
        context.fillRect(x * 8, y * 16, 8, 16);
        if (cells[i] !== 32) {
          context.fillStyle = palette[attr & 15];
          context.fillText(String.fromCharCode(cells[i]), x * 8, y * 16 + 13, 8);
        }
      }
    }
  }
};

window.addEventListener("keydown", (event) => {
  if (event.altKey || event.ctrlKey || event.metaKey) return;
  if (event.target instanceof HTMLButtonElement &&
      (event.key === " " || event.key === "Enter")) return;
  const key = keyCodes.get(event.key.length === 1 ? event.key.toLowerCase() : event.key);
  if (!key) return;
  event.preventDefault();
  if (!event.repeat || key <= 4) enqueue(key);
});

for (const button of controls) {
  button.addEventListener("click", () => enqueue(Number(button.dataset.key)));
}
