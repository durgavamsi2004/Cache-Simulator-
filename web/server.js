const express = require("express");
const multer = require("multer");
const { exec } = require("child_process");
const path = require("path");

const app = express();

const upload = multer({
    dest: "uploads/"
});

app.use(express.static("public"));

app.post("/run", upload.single("trace"), (req, res) => {

    const tracePath = req.file.path;

    const exePath =
        path.join(__dirname, "..", "cache_sim", "cache_sim.exe");

    const command =
        `"${exePath}" 32768 64 4 2 0 0 0 0 ${tracePath}`;

    exec(command, (error, stdout, stderr) => {

        if (error) {
            res.send("<pre>ERROR:\n" + stderr + "</pre>");
            return;
        }

        res.send("<pre>" + stdout + "</pre>");
    });

});

app.listen(3000, () =>
    console.log("Server running on http://localhost:3000")
);