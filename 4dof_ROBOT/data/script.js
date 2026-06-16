const servos = [
  {name:"Base", min:0, max:180},
  {name:"Shoulder", min:50, max:150},
  {name:"Elbow", min:0, max:180},
  {name:"Wrist", min:0, max:180},
  {name:"Gripper", min:90, max:130}
];

let currentAngles = [0,0,0,0,0];

const container = document.getElementById("controls");

// Create UI
servos.forEach((s, i) => {

  let extra = "";

  // 🔥 FIXED GRIPPER BUTTONS (SHORT TEXT)
  if (i === 4) {
    extra = `
      <button class="action" onclick="setServo(${i}, 130)">REL</button>
      <button class="action danger" onclick="setServo(${i}, 90)">GRIP</button>
    `;
  }

  container.innerHTML += `
    <div class="control-card">
      <p>${s.name}: <span id="v${i}" class="value">--</span></p>
      <div class="control-row">
        <button onclick="changeServo(${i}, -1)">-</button>
        <button onclick="changeServo(${i}, 1)">+</button>
        ${extra}
      </div>
    </div>
  `;
});

// Change value
function changeServo(i, step) {
  let val = currentAngles[i] + step;

  if (val < servos[i].min) val = servos[i].min;
  if (val > servos[i].max) val = servos[i].max;

  setServo(i, val);
}

// Set value
function setServo(i, value) {
  currentAngles[i] = value;
  document.getElementById("v"+i).innerText = value;

  fetch(`/set?servo=${i}&angle=${value}`);
}

// Mode
function setMode(mode) {
  fetch(`/mode?mode=${mode}`);
}

// Home
function goHome() {
  fetch("/home");
}

// Presets
function goPick() {
  fetch("/pick");
}

function goPlace() {
  fetch("/place");
}

// Sync
function updateStatus() {
  fetch("/status")
    .then(res => res.json())
    .then(data => {

      document.getElementById("mode").innerText = data.mode;
      document.getElementById("status").innerText = data.status;

      data.angles.forEach((a, i) => {
        currentAngles[i] = a;
        document.getElementById("v"+i).innerText = a;
      });

    });
}

updateStatus();
setInterval(updateStatus, 1000);