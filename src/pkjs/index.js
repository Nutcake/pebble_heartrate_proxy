var Clay = require("@rebble/clay");
var clayConfig = require("./config");
var clay = new Clay(clayConfig);

var targetHost = "http://192.168.0.10:16767";

var xhrRequest = function (url, type, callback) {
  var xhr = new XMLHttpRequest();
  xhr.onload = function () {
    callback(this.responseText);
  };
  xhr.open(type, url);
  xhr.send();
};

Pebble.addEventListener("appmessage", function (e) {
  var target = e.payload["TARGET_HOST"];
  if (target) {
    targetHost = target;
    console.log("Target host set to: " + targetHost);
  }
  var hr = e.payload["HEARTRATE"];
  if (hr && hr > 0) {
    xhrRequest(targetHost + "?hr=" + hr, "POST", () => {});
  }
});
