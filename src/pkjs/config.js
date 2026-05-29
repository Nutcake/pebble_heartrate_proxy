module.exports = [
  {
    type: "heading",
    defaultValue: "Heartrate Proxy Settings",
  },
  {
    type: "section",
    items: [
      {
        type: "heading",
        defaultValue: "System",
      },
      {
        type: "input",
        messageKey: "TargetHostSetting",
        defaultValue: "http://192.168.0.1",
        label: "Target Host Address",
      },
    ],
  },
  {
    type: "submit",
    defaultValue: "Save Settings",
  },
];
