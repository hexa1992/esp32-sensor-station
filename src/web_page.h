#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="de">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#17202a">
  <title>Sensor Station</title>
  <style>
    :root {
      color-scheme: light;
      --ink: #17202a;
      --muted: #68727f;
      --line: #dce2e7;
      --paper: #fbfcf8;
      --panel: #ffffff;
      --teal: #00a895;
      --blue: #315ebd;
      --amber: #f0a43a;
      --coral: #e46e56;
      --shadow: 0 18px 55px rgba(23, 32, 42, 0.12);
      --battery-fill: 0%;
      --humidity-fill: 0%;
    }

    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      min-height: 100vh;
      background:
        linear-gradient(120deg, rgba(0, 168, 149, 0.10), transparent 38%),
        linear-gradient(240deg, rgba(49, 94, 189, 0.11), transparent 34%),
        var(--paper);
      color: var(--ink);
      font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
    }

    button,
    input,
    select {
      font: inherit;
    }

    .topbar {
      position: sticky;
      top: 0;
      z-index: 5;
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 18px;
      padding: 14px clamp(16px, 4vw, 42px);
      background: rgba(251, 252, 248, 0.86);
      border-bottom: 1px solid rgba(220, 226, 231, 0.9);
      backdrop-filter: blur(18px);
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 12px;
      min-width: 0;
    }

    .mark {
      width: 38px;
      height: 38px;
      border-radius: 8px;
      background:
        linear-gradient(135deg, var(--teal), var(--blue));
      box-shadow: inset 0 0 0 1px rgba(255, 255, 255, 0.45);
      position: relative;
      flex: 0 0 auto;
    }

    .mark::after {
      content: "";
      position: absolute;
      width: 13px;
      height: 13px;
      border-radius: 50%;
      right: 7px;
      top: 7px;
      background: #fff;
      opacity: 0.92;
    }

    .brand strong {
      display: block;
      font-size: 16px;
      line-height: 1.1;
    }

    .brand small {
      display: block;
      color: var(--muted);
      margin-top: 3px;
      white-space: nowrap;
      overflow: hidden;
      text-overflow: ellipsis;
      max-width: min(58vw, 460px);
    }

    .badges {
      display: flex;
      align-items: center;
      gap: 8px;
      flex-wrap: wrap;
      justify-content: flex-end;
    }

    .badge {
      display: inline-flex;
      align-items: center;
      min-height: 30px;
      padding: 0 11px;
      border-radius: 999px;
      background: #eef2f4;
      color: #40505d;
      border: 1px solid transparent;
      font-size: 13px;
      font-weight: 700;
      white-space: nowrap;
    }

    .badge.ok {
      background: rgba(0, 168, 149, 0.14);
      color: #007b6d;
      border-color: rgba(0, 168, 149, 0.22);
    }

    .badge.warn {
      background: rgba(240, 164, 58, 0.17);
      color: #8b590f;
      border-color: rgba(240, 164, 58, 0.28);
    }

    .shell {
      width: min(1180px, calc(100% - 28px));
      margin: 0 auto;
      padding: clamp(18px, 4vw, 42px) 0 38px;
    }

    .headline {
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto;
      gap: 18px;
      align-items: end;
      margin-bottom: 18px;
    }

    h1 {
      margin: 0;
      font-size: clamp(28px, 5vw, 54px);
      line-height: 0.98;
      letter-spacing: 0;
    }

    .headline p {
      margin: 10px 0 0;
      color: var(--muted);
      max-width: 640px;
      line-height: 1.55;
    }

    .refresh {
      display: flex;
      align-items: center;
      gap: 8px;
      color: var(--muted);
      font-size: 13px;
      white-space: nowrap;
    }

    .pulse {
      width: 9px;
      height: 9px;
      border-radius: 50%;
      background: var(--teal);
      box-shadow: 0 0 0 0 rgba(0, 168, 149, 0.45);
      animation: pulse 2s infinite;
    }

    @keyframes pulse {
      0% { box-shadow: 0 0 0 0 rgba(0, 168, 149, 0.42); }
      70% { box-shadow: 0 0 0 9px rgba(0, 168, 149, 0); }
      100% { box-shadow: 0 0 0 0 rgba(0, 168, 149, 0); }
    }

    .metrics {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 14px;
      margin-bottom: 14px;
    }

    .metric,
    .panel {
      background: rgba(255, 255, 255, 0.92);
      border: 1px solid rgba(220, 226, 231, 0.9);
      border-radius: 8px;
      box-shadow: var(--shadow);
    }

    .metric {
      min-height: 160px;
      padding: 18px;
      display: flex;
      flex-direction: column;
      justify-content: space-between;
      overflow: hidden;
    }

    .metric span,
    .panel-label {
      color: var(--muted);
      font-size: 12px;
      text-transform: uppercase;
      letter-spacing: 0;
      font-weight: 800;
    }

    .metric strong {
      display: block;
      font-size: clamp(30px, 4.6vw, 48px);
      line-height: 1;
      letter-spacing: 0;
      margin: 18px 0 8px;
    }

    .metric small {
      color: var(--muted);
      line-height: 1.35;
    }

    .metric.temperature {
      color: #0f3f44;
      background:
        linear-gradient(145deg, rgba(0, 168, 149, 0.24), rgba(255, 255, 255, 0.94) 58%),
        #fff;
    }

    .metric.humidity {
      color: #193f79;
      background:
        linear-gradient(145deg, rgba(49, 94, 189, 0.20), rgba(255, 255, 255, 0.94) 62%),
        #fff;
    }

    .metric.battery {
      color: #573b0d;
      background:
        linear-gradient(145deg, rgba(240, 164, 58, 0.25), rgba(255, 255, 255, 0.94) 62%),
        #fff;
    }

    .metric.network {
      color: #5b2b24;
      background:
        linear-gradient(145deg, rgba(228, 110, 86, 0.18), rgba(255, 255, 255, 0.94) 62%),
        #fff;
    }

    .workspace {
      display: grid;
      grid-template-columns: minmax(0, 1.15fr) minmax(330px, 0.85fr);
      gap: 14px;
      align-items: start;
    }

    .panel {
      padding: 20px;
    }

    .panel h2 {
      margin: 6px 0 18px;
      font-size: 20px;
      line-height: 1.1;
      letter-spacing: 0;
    }

    .status-grid {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 12px;
    }

    .status-row {
      min-height: 68px;
      padding: 13px 0;
      border-top: 1px solid var(--line);
    }

    .status-row b {
      display: block;
      margin-top: 6px;
      font-size: 17px;
      line-height: 1.25;
      overflow-wrap: anywhere;
    }

    .status-row span {
      color: var(--muted);
      font-size: 12px;
      text-transform: uppercase;
      font-weight: 800;
      letter-spacing: 0;
    }

    .bars {
      display: grid;
      gap: 16px;
      margin-top: 18px;
    }

    .bar-label {
      display: flex;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 8px;
      color: var(--muted);
      font-size: 13px;
      font-weight: 700;
    }

    .bar {
      height: 12px;
      overflow: hidden;
      border-radius: 999px;
      background: #eef2f4;
      border: 1px solid #e0e7ec;
    }

    .bar > i {
      display: block;
      height: 100%;
      width: var(--humidity-fill);
      min-width: 0;
      background: linear-gradient(90deg, var(--blue), var(--teal));
      border-radius: inherit;
      transition: width 420ms ease;
    }

    .wifi-panel {
      display: grid;
      gap: 13px;
    }

    .wifi-network-list {
      min-height: 64px;
      max-height: 260px;
      overflow-y: auto;
      border: 1px solid #cfd8df;
      border-radius: 8px;
      background: #fff;
    }

    .wifi-network-empty {
      min-height: 64px;
      display: grid;
      place-items: center;
      padding: 15px;
      color: var(--muted);
      text-align: center;
      font-size: 13px;
    }

    .wifi-network-option {
      width: 100%;
      min-height: 62px;
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto;
      align-items: center;
      gap: 14px;
      padding: 11px 13px;
      border: 0;
      border-bottom: 1px solid #edf0f2;
      background: #fff;
      color: var(--ink);
      text-align: left;
      cursor: pointer;
    }

    .wifi-network-option:last-child {
      border-bottom: 0;
    }

    .wifi-network-option:hover {
      background: #f7f9f8;
    }

    .wifi-network-option.selected {
      background: #eaf5f2;
      box-shadow: inset 4px 0 0 var(--teal);
    }

    .wifi-network-name {
      display: block;
      overflow: hidden;
      font-weight: 800;
      text-overflow: ellipsis;
      white-space: nowrap;
    }

    .wifi-network-meta {
      display: block;
      margin-top: 4px;
      color: var(--muted);
      font-size: 11px;
    }

    .wifi-signal {
      width: 27px;
      height: 20px;
      display: flex;
      align-items: flex-end;
      gap: 2px;
      flex: 0 0 auto;
    }

    .wifi-signal i {
      width: 4px;
      display: block;
      background: #d3dade;
      border-radius: 1px 1px 0 0;
    }

    .wifi-signal i:nth-child(1) { height: 5px; }
    .wifi-signal i:nth-child(2) { height: 9px; }
    .wifi-signal i:nth-child(3) { height: 14px; }
    .wifi-signal i:nth-child(4) { height: 19px; }
    .wifi-signal.level-1 i:nth-child(-n+1),
    .wifi-signal.level-2 i:nth-child(-n+2),
    .wifi-signal.level-3 i:nth-child(-n+3),
    .wifi-signal.level-4 i:nth-child(-n+4) { background: var(--teal); }

    .access-panel {
      display: grid;
      grid-column: 1 / -1;
      gap: 13px;
    }

    .access-grid {
      display: grid;
      grid-template-columns: minmax(0, 1fr) minmax(260px, 0.55fr);
      gap: 12px;
      align-items: end;
    }

    .mqtt-panel,
    .update-panel {
      display: grid;
      gap: 14px;
      grid-column: 1 / -1;
    }

    .settings-grid {
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      gap: 12px;
      align-items: end;
    }

    .update-form {
      display: grid;
      grid-template-columns: minmax(0, 1.2fr) minmax(220px, 0.8fr) auto;
      gap: 12px;
      align-items: end;
    }

    .field {
      display: grid;
      gap: 7px;
    }

    label {
      color: var(--muted);
      font-size: 12px;
      text-transform: uppercase;
      letter-spacing: 0;
      font-weight: 800;
    }

    input,
    select {
      width: 100%;
      min-height: 46px;
      border: 1px solid #cfd8df;
      border-radius: 8px;
      background: #fff;
      color: var(--ink);
      padding: 0 12px;
      outline: none;
    }

    .unit-input {
      position: relative;
      display: block;
    }

    .unit-input input {
      padding-right: 58px;
    }

    .unit-input span {
      position: absolute;
      right: 12px;
      top: 50%;
      transform: translateY(-50%);
      color: var(--muted);
      font-size: 13px;
      font-weight: 800;
      pointer-events: none;
    }

    input[type="file"] {
      padding: 11px 12px;
    }

    input[type="checkbox"] {
      width: 18px;
      min-height: 18px;
      accent-color: var(--teal);
      box-shadow: none;
    }

    input:focus,
    select:focus {
      border-color: var(--blue);
      box-shadow: 0 0 0 3px rgba(49, 94, 189, 0.14);
    }

    .login-screen {
      position: fixed;
      inset: 0;
      z-index: 80;
      display: none;
      place-items: center;
      padding: 22px;
      background: rgba(244, 247, 248, 0.96);
    }

    body.login-required .login-screen {
      display: grid;
    }

    body.login-required .dashboard-layout {
      pointer-events: none;
      user-select: none;
      filter: saturate(0.75);
    }

    .login-card {
      width: min(420px, 100%);
      display: grid;
      gap: 15px;
      border: 1px solid var(--line);
      border-radius: 8px;
      padding: 24px;
      background: #fff;
      box-shadow: 0 24px 70px rgba(24, 35, 44, 0.16);
    }

    .login-card h1 {
      margin: 0;
      font-size: 28px;
      letter-spacing: 0;
    }

    .login-card p {
      margin: 0;
      color: var(--muted);
      line-height: 1.5;
    }

    .login-form {
      display: grid;
      gap: 12px;
    }

    .check-row {
      min-height: 46px;
      display: flex;
      align-items: center;
      gap: 10px;
      padding: 0 12px;
      border: 1px solid #cfd8df;
      border-radius: 8px;
      background: #fff;
      color: var(--ink);
      text-transform: none;
      font-size: 14px;
      font-weight: 800;
    }

    .actions {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 4px;
    }

    button {
      min-height: 46px;
      border: 0;
      border-radius: 8px;
      padding: 0 14px;
      cursor: pointer;
      font-weight: 800;
      color: #fff;
      background: var(--ink);
      transition: transform 140ms ease, opacity 140ms ease;
    }

    button:hover {
      transform: translateY(-1px);
    }

    button:disabled {
      cursor: not-allowed;
      opacity: 0.65;
      transform: none;
    }

    button.primary {
      background: linear-gradient(135deg, var(--teal), var(--blue));
    }

    button.secondary {
      background: #eef2f4;
      color: #263642;
      border: 1px solid #dce2e7;
    }

    button.danger {
      background: #fff0ed;
      color: #a94431;
      border: 1px solid rgba(228, 110, 86, 0.28);
    }

    .maintenance-actions {
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto;
      gap: 10px;
      margin-top: 6px;
      align-items: end;
    }

    .maintenance-actions .field {
      min-width: min(260px, 100%);
    }

    .mode-actions {
      grid-template-columns: repeat(4, minmax(0, 1fr));
    }

    .estimate-strip {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(130px, 1fr));
      gap: 12px;
      padding: 14px 0 0;
      border-top: 1px solid var(--line);
    }

    .estimate-strip span {
      color: var(--muted);
      display: block;
      font-size: 12px;
      font-weight: 800;
      letter-spacing: 0;
      text-transform: uppercase;
    }

    .estimate-strip b {
      display: block;
      margin-top: 5px;
      font-size: 18px;
      line-height: 1.2;
    }

    .battery-visual {
      display: grid;
      grid-template-columns: 132px minmax(0, 1fr);
      gap: 18px;
      align-items: center;
      padding-top: 8px;
    }

    .battery-calibration {
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto auto;
      gap: 10px;
      align-items: end;
      padding-top: 4px;
    }

    .battery-shell {
      position: relative;
      width: 132px;
      aspect-ratio: 1 / 1.62;
      border: 3px solid #263642;
      border-radius: 8px;
      padding: 7px;
      background: #fff;
    }

    .battery-shell::before {
      content: "";
      position: absolute;
      width: 52px;
      height: 10px;
      left: 50%;
      top: -13px;
      transform: translateX(-50%);
      background: #263642;
      border-radius: 5px 5px 0 0;
    }

    .battery-level {
      position: absolute;
      left: 7px;
      right: 7px;
      bottom: 7px;
      height: var(--battery-fill);
      max-height: calc(100% - 14px);
      min-height: 0;
      border-radius: 5px;
      background: linear-gradient(0deg, var(--amber), var(--teal));
      transition: height 420ms ease;
    }

    .battery-copy b {
      display: block;
      font-size: clamp(34px, 6vw, 56px);
      line-height: 1;
      margin-bottom: 8px;
    }

    .battery-copy span {
      color: var(--muted);
      line-height: 1.45;
    }

    .notice {
      min-height: 22px;
      color: var(--muted);
      font-size: 13px;
      line-height: 1.45;
    }

    .notice.good {
      color: #007b6d;
      font-weight: 700;
    }

    .notice.bad {
      color: #a94431;
      font-weight: 700;
    }

    .progress-wrap {
      display: grid;
      gap: 8px;
    }

    progress {
      width: 100%;
      height: 12px;
      border: 0;
      border-radius: 999px;
      overflow: hidden;
      background: #eef2f4;
    }

    progress::-webkit-progress-bar {
      background: #eef2f4;
      border-radius: 999px;
    }

    progress::-webkit-progress-value {
      background: linear-gradient(90deg, var(--teal), var(--blue));
      border-radius: 999px;
    }

    progress::-moz-progress-bar {
      background: linear-gradient(90deg, var(--teal), var(--blue));
      border-radius: 999px;
    }

    @media (max-width: 980px) {
      .metrics {
        grid-template-columns: repeat(2, minmax(0, 1fr));
      }

      .workspace {
        grid-template-columns: 1fr;
      }
    }

    @media (max-width: 660px) {
      .topbar {
        align-items: flex-start;
        flex-direction: column;
      }

      .headline {
        grid-template-columns: 1fr;
      }

      .badges {
        justify-content: flex-start;
      }

      .headline {
        display: block;
      }

      .refresh {
        margin-top: 14px;
      }

      .metrics,
      .status-grid,
      .actions,
      .battery-visual,
      .battery-calibration,
      .access-grid,
      .settings-grid,
      .estimate-strip,
      .maintenance-actions,
      .update-form {
        grid-template-columns: 1fr;
      }

      .battery-shell {
        width: min(132px, 52vw);
      }
    }

    /* Dashboard shell, aligned with the first-run setup design. */
    body {
      background: #f3f5f4;
    }

    .dashboard-layout {
      min-height: 100vh;
      display: grid;
      grid-template-columns: 286px minmax(0, 1fr);
    }

    .dashboard-sidebar {
      position: sticky;
      top: 0;
      height: 100vh;
      padding: 32px 28px 26px;
      display: flex;
      flex-direction: column;
      color: #fff;
      background: #11171c;
      overflow: hidden;
      z-index: 20;
    }

    .dashboard-sidebar::after {
      content: "";
      position: absolute;
      right: 0;
      bottom: 0;
      width: 6px;
      height: 34%;
      background: var(--teal);
    }

    .dashboard-sidebar .brand {
      gap: 13px;
    }

    .dashboard-sidebar .mark {
      width: 42px;
      height: 42px;
      border-radius: 6px;
      background: var(--teal);
      box-shadow: none;
    }

    .dashboard-sidebar .mark::before,
    .dashboard-sidebar .mark::after {
      content: "";
      position: absolute;
      border-radius: 50%;
      background: #fff;
    }

    .dashboard-sidebar .mark::before {
      width: 15px;
      height: 15px;
      left: 8px;
      bottom: 8px;
      opacity: 0.95;
    }

    .dashboard-sidebar .mark::after {
      width: 8px;
      height: 8px;
      right: 8px;
      top: 8px;
      opacity: 0.7;
    }

    .dashboard-sidebar .brand strong {
      color: #fff;
      font-size: 17px;
    }

    .dashboard-sidebar .brand small {
      max-width: 170px;
      color: #91a0aa;
      font-size: 12px;
    }

    .dashboard-nav {
      display: grid;
      gap: 4px;
      margin-top: 66px;
    }

    .nav-button {
      width: 100%;
      min-height: 56px;
      display: grid;
      grid-template-columns: 34px minmax(0, 1fr);
      gap: 12px;
      align-items: center;
      padding: 8px 10px;
      border: 0;
      border-radius: 5px;
      color: #7f8d97;
      background: transparent;
      text-align: left;
    }

    .nav-button:hover {
      color: #fff;
      background: #1a232a;
      transform: none;
    }

    .nav-button.active {
      color: #fff;
      background: #1d282e;
      box-shadow: inset 4px 0 0 var(--teal);
    }

    .nav-index {
      width: 30px;
      height: 30px;
      display: grid;
      place-items: center;
      border: 1px solid #46535c;
      border-radius: 50%;
      color: #a8b3ba;
      font-size: 11px;
      font-weight: 800;
    }

    .nav-button.active .nav-index {
      color: #07110f;
      border-color: var(--teal);
      background: var(--teal);
    }

    .nav-copy b {
      display: block;
      font-size: 14px;
    }

    .nav-copy small {
      display: block;
      margin-top: 3px;
      color: #62717a;
      font-size: 11px;
      font-weight: 600;
    }

    .sidebar-status {
      display: grid;
      gap: 9px;
      margin-top: auto;
      padding-top: 22px;
      border-top: 1px solid #303b43;
    }

    .sidebar-status .badge {
      width: fit-content;
      min-height: 27px;
      border-radius: 4px;
      font-size: 11px;
    }

    .dashboard-main {
      min-width: 0;
      min-height: 100vh;
      background: #f7f8f7;
    }

    .mobile-bar {
      display: none;
    }

    .dashboard-view {
      display: none;
      width: min(1120px, calc(100% - 64px));
      margin: 0 auto;
      padding: 54px 0 46px;
      animation: dashboard-in 220ms ease both;
    }

    .dashboard-view.active {
      display: block;
    }

    @keyframes dashboard-in {
      from { opacity: 0; transform: translateY(7px); }
      to { opacity: 1; transform: translateY(0); }
    }

    .view-header {
      display: flex;
      align-items: flex-end;
      justify-content: space-between;
      gap: 24px;
      margin-bottom: 28px;
    }

    .view-eyebrow {
      margin: 0 0 10px;
      color: #007e70;
      font-size: 12px;
      font-weight: 850;
      text-transform: uppercase;
    }

    .view-header h1 {
      font-size: clamp(34px, 5vw, 52px);
      line-height: 1.05;
    }

    .view-header p:not(.view-eyebrow) {
      max-width: 650px;
      margin: 12px 0 0;
      color: var(--muted);
      line-height: 1.55;
    }

    .dashboard-view .metrics {
      margin-bottom: 16px;
    }

    body.sensor-lm75 .humidity-only {
      display: none !important;
    }

    body.sensor-lm75 .metrics {
      grid-template-columns: repeat(3, minmax(0, 1fr));
    }

    .dashboard-view .metric,
    .dashboard-view .panel {
      box-shadow: 0 14px 44px rgba(17, 23, 28, 0.08);
    }

    .view-grid {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 16px;
      align-items: start;
    }

    .view-grid.single {
      grid-template-columns: 1fr;
    }

    .view-grid .panel {
      min-width: 0;
    }

    .view-grid .wide {
      grid-column: 1 / -1;
    }

    .dashboard-view .access-panel,
    .dashboard-view .mqtt-panel,
    .dashboard-view .update-panel {
      grid-column: auto;
    }

    .section-intro {
      margin: -6px 0 16px;
      color: var(--muted);
      line-height: 1.5;
      font-size: 14px;
    }

    .maintenance-panel {
      display: grid;
      gap: 14px;
    }

    .hardware-panel {
      display: grid;
      gap: 18px;
    }

    .hardware-note {
      padding: 15px 17px;
      border-left: 4px solid var(--teal);
      background: #eef5f3;
      color: #3e5059;
      font-size: 13px;
      line-height: 1.55;
    }

    .settings-divider {
      height: 1px;
      background: var(--line);
    }

    .hardware-status {
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      gap: 12px;
    }

    .device-info-panel,
    .debug-panel {
      grid-column: 1 / -1;
    }

    .device-info-grid {
      display: grid;
      grid-template-columns: repeat(4, minmax(0, 1fr));
      gap: 0 18px;
      border-top: 1px solid var(--line);
    }

    .device-info-item {
      min-height: 76px;
      padding: 15px 0;
      border-bottom: 1px solid var(--line);
    }

    .device-info-item span {
      display: block;
      color: var(--muted);
      font-size: 11px;
      font-weight: 800;
      text-transform: uppercase;
    }

    .device-info-item b {
      display: block;
      margin-top: 7px;
      font-size: 15px;
      line-height: 1.35;
      overflow-wrap: anywhere;
    }

    .resource-grid {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 24px;
      margin-top: 24px;
    }

    .resource-head {
      display: flex;
      align-items: baseline;
      justify-content: space-between;
      gap: 16px;
      margin-bottom: 9px;
    }

    .resource-head b {
      font-size: 14px;
    }

    .resource-head span {
      color: var(--muted);
      font-size: 12px;
      text-align: right;
    }

    .resource-track {
      height: 11px;
      overflow: hidden;
      border: 1px solid #dfe5e7;
      border-radius: 999px;
      background: #edf1f1;
    }

    .resource-track i {
      display: block;
      width: 0%;
      height: 100%;
      border-radius: inherit;
      background: var(--teal);
      transition: width 300ms ease;
    }

    .resource-track.flash i {
      background: var(--blue);
    }

    .resource-foot {
      margin-top: 8px;
      color: var(--muted);
      font-size: 11px;
      line-height: 1.4;
    }

    .debug-panel {
      display: grid;
      gap: 16px;
    }

    .debug-header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 18px;
    }

    .debug-toggle {
      min-height: 42px;
      display: flex;
      align-items: center;
      gap: 10px;
      color: var(--ink);
      font-size: 13px;
      font-weight: 800;
      text-transform: none;
      cursor: pointer;
    }

    .debug-content[hidden] {
      display: none;
    }

    .debug-tools {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 10px;
    }

    .debug-tools span {
      color: var(--muted);
      font-size: 12px;
    }

    .debug-tools button {
      min-height: 36px;
    }

    .debug-console {
      width: 100%;
      min-height: 240px;
      max-height: 430px;
      margin: 0;
      padding: 16px;
      overflow: auto;
      border: 1px solid #2c3941;
      border-radius: 6px;
      background: #11171c;
      color: #c8e7df;
      font: 12px/1.65 ui-monospace, SFMono-Regular, Consolas, "Liberation Mono", monospace;
      white-space: pre-wrap;
      overflow-wrap: anywhere;
    }

    .mobile-menu-button,
    .mobile-close-button {
      width: 42px;
      min-width: 42px;
      min-height: 42px;
      padding: 0;
      border-radius: 5px;
      background: #1b252c;
      position: relative;
    }

    .mobile-menu-button::before,
    .mobile-menu-button::after,
    .mobile-menu-button span {
      content: "";
      position: absolute;
      width: 18px;
      height: 2px;
      left: 12px;
      background: #fff;
    }

    .mobile-menu-button::before { top: 13px; }
    .mobile-menu-button span { top: 20px; }
    .mobile-menu-button::after { top: 27px; }

    .mobile-close-button {
      display: none;
      color: #fff;
      font-size: 24px;
    }

    .sidebar-backdrop {
      display: none;
    }

    @media (max-width: 1060px) {
      .dashboard-layout {
        grid-template-columns: 238px minmax(0, 1fr);
      }

      .dashboard-sidebar {
        padding: 26px 20px 22px;
      }

      .dashboard-nav {
        margin-top: 46px;
      }

      .nav-copy small {
        display: none;
      }

      .dashboard-view {
        width: min(900px, calc(100% - 42px));
      }

      .dashboard-view .metrics {
        grid-template-columns: repeat(2, minmax(0, 1fr));
      }
    }

    @media (max-width: 760px) {
      .dashboard-layout {
        display: block;
      }

      .dashboard-sidebar {
        position: fixed;
        left: 0;
        top: 0;
        width: min(286px, 84vw);
        height: 100vh;
        transform: translateX(-102%);
        transition: transform 180ms ease;
      }

      body.menu-open {
        overflow: hidden;
      }

      body.menu-open .dashboard-sidebar {
        transform: translateX(0);
      }

      .mobile-close-button {
        display: block;
        position: absolute;
        top: 26px;
        right: 18px;
      }

      .sidebar-backdrop {
        position: fixed;
        inset: 0;
        z-index: 15;
        background: rgba(9, 14, 17, 0.52);
      }

      body.menu-open .sidebar-backdrop {
        display: block;
      }

      .mobile-bar {
        position: sticky;
        top: 0;
        z-index: 10;
        min-height: 66px;
        display: flex;
        align-items: center;
        gap: 12px;
        padding: 12px 18px;
        color: #fff;
        background: #11171c;
        border-bottom: 4px solid var(--teal);
      }

      .mobile-bar b {
        display: block;
        font-size: 15px;
      }

      .mobile-bar small {
        display: block;
        margin-top: 2px;
        color: #91a0aa;
        font-size: 11px;
      }

      .dashboard-view {
        width: calc(100% - 30px);
        padding: 34px 0 30px;
      }

      .view-header {
        display: block;
        margin-bottom: 22px;
      }

      .view-header h1 {
        font-size: 34px;
      }

      .view-header .refresh {
        margin-top: 15px;
      }

      .view-grid,
      .dashboard-view .metrics,
      .status-grid,
      .actions,
      .battery-visual,
      .battery-calibration,
      .access-grid,
      .settings-grid,
      .estimate-strip,
      .maintenance-actions,
      .update-form {
        grid-template-columns: 1fr;
      }

      .device-info-grid,
      .resource-grid,
      .hardware-status {
        grid-template-columns: 1fr;
      }

      .debug-header,
      .debug-tools {
        align-items: flex-start;
        flex-direction: column;
      }

      .view-grid .wide {
        grid-column: auto;
      }

      .metric {
        min-height: 142px;
      }
    }
  </style>
</head>
<body class="login-required">
  <div class="login-screen" id="loginScreen">
    <div class="login-card">
      <div>
        <div class="panel-label">Login</div>
        <h1 id="loginTitle">Sensor Station</h1>
      </div>
      <p>Gib einmal dein Passwort ein. Danach kannst du Einstellungen, MQTT, OTA und Wartung ohne weitere Passwortabfragen nutzen.</p>
      <form class="login-form" id="loginForm">
        <div class="field">
          <label for="loginPassword">Passwort</label>
          <input id="loginPassword" type="password" autocomplete="current-password" placeholder="Passwort eingeben">
        </div>
        <label class="check-row" for="rememberLogin"><input id="rememberLogin" type="checkbox">Auf diesem Gerät merken</label>
        <button class="primary" id="loginBtn" type="submit">Anmelden</button>
      </form>
      <div class="notice" id="loginMessage"></div>
    </div>
  </div>
  <div class="dashboard-layout">
    <aside class="dashboard-sidebar" id="dashboardSidebar">
      <div class="brand">
        <span class="mark" aria-hidden="true"></span>
        <div>
          <strong id="deviceTitle">Sensor Station</strong>
          <small id="deviceLine">ESP32 Feather</small>
        </div>
      </div>
      <button class="mobile-close-button" id="mobileCloseBtn" type="button" aria-label="Menü schließen">&times;</button>

      <nav class="dashboard-nav" aria-label="Hauptnavigation">
        <button class="nav-button active" type="button" data-view-target="overview">
          <span class="nav-index">1</span>
          <span class="nav-copy"><b>Übersicht</b><small>Messwerte und Status</small></span>
        </button>
        <button class="nav-button" type="button" data-view-target="network">
          <span class="nav-index">2</span>
          <span class="nav-copy"><b>Netzwerk &amp; Akku</b><small>WLAN und Kalibrierung</small></span>
        </button>
        <button class="nav-button" type="button" data-view-target="mqtt">
          <span class="nav-index">3</span>
          <span class="nav-copy"><b>MQTT &amp; Betrieb</b><small>Broker und Energiesparen</small></span>
        </button>
        <button class="nav-button" type="button" data-view-target="firmware">
          <span class="nav-index">4</span>
          <span class="nav-copy"><b>Firmware</b><small>OTA-Update installieren</small></span>
        </button>
        <button class="nav-button" type="button" data-view-target="device-settings">
          <span class="nav-index">5</span>
          <span class="nav-copy"><b>Einstellungen</b><small>Hardware und Energie</small></span>
        </button>
        <button class="nav-button" type="button" data-view-target="access">
          <span class="nav-index">6</span>
          <span class="nav-copy"><b>Zugriff</b><small>Passwort und Wartung</small></span>
        </button>
      </nav>

      <div class="sidebar-status">
        <span class="badge warn" id="stationBadge">WLAN wartet</span>
        <span class="badge ok" id="apBadge">Setup aktiv</span>
      </div>
    </aside>

    <div class="sidebar-backdrop" id="sidebarBackdrop"></div>

    <main class="dashboard-main">
      <header class="mobile-bar">
        <button class="mobile-menu-button" id="mobileMenuBtn" type="button" aria-label="Menü öffnen"><span></span></button>
        <div>
          <b id="mobileDeviceTitle">Sensor Station</b>
          <small id="mobileViewName">Übersicht</small>
        </div>
      </header>

      <section class="dashboard-view active" data-view="overview">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Raumklima</p>
            <h1>Messwerte in Echtzeit</h1>
            <p id="sensorSummary">Temperatur, Luftfeuchte, Taupunkt und Akkustand werden direkt vom Sensor gelesen.</p>
          </div>
          <div class="refresh"><i class="pulse"></i><span id="updated">Aktualisiere...</span></div>
        </header>

        <div class="metrics" aria-label="Messwerte">
          <article class="metric temperature">
            <span>Temperatur</span>
            <div>
              <strong id="temperature">--</strong>
              <small id="temperatureSub">Sensor wird gelesen</small>
            </div>
          </article>
          <article class="metric humidity humidity-only">
            <span>Luftfeuchte</span>
            <div>
              <strong id="humidity">--</strong>
              <small id="humiditySub">SHT45</small>
            </div>
          </article>
          <article class="metric battery">
            <span>Akku</span>
            <div>
              <strong id="battery">--</strong>
              <small id="batterySub">LiPo-Messung</small>
            </div>
          </article>
          <article class="metric network">
            <span>Netzwerk</span>
            <div>
              <strong id="network">--</strong>
              <small id="networkSub">Setup-Access-Point</small>
            </div>
          </article>
        </div>

        <div class="view-grid single">
          <div class="panel">
            <div class="panel-label">System</div>
            <h2>Live-Status</h2>
            <div class="status-grid">
              <div class="status-row humidity-only"><span>Taupunkt</span><b id="dewPoint">--</b></div>
              <div class="status-row"><span>Signal</span><b id="signal">--</b></div>
              <div class="status-row"><span>Lokale IP-Adresse</span><b id="stationIp">--</b></div>
              <div class="status-row"><span>Lokale Adresse</span><b id="mdnsUrl">--</b></div>
              <div class="status-row"><span>Setup-IP-Adresse</span><b id="apIp">192.168.4.1</b></div>
              <div class="status-row"><span>Laufzeit</span><b id="uptime">--</b></div>
              <div class="status-row"><span>Sensor</span><b id="sensorState">--</b></div>
            </div>
            <div class="bars humidity-only">
              <div>
                <div class="bar-label"><span>Luftfeuchte</span><span id="humidityBarLabel">--</span></div>
                <div class="bar"><i></i></div>
              </div>
            </div>
          </div>
        </div>
      </section>

      <section class="dashboard-view" data-view="network">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Verbindungen</p>
            <h1>Netzwerk &amp; Akku</h1>
            <p>Verwalte die WLAN-Verbindung und gleiche die Spannungsmessung mit einem Multimeter ab.</p>
          </div>
        </header>

        <div class="view-grid">
          <div class="panel wifi-panel">
            <div>
              <div class="panel-label">WLAN</div>
              <h2>Verbindung</h2>
            </div>
            <div class="field">
              <label>Gefundene Netzwerke</label>
              <input id="ssidSelect" type="hidden">
              <div class="wifi-network-list" id="ssidList">
                <div class="wifi-network-empty">Netzwerke werden gesucht...</div>
              </div>
            </div>
            <div class="field">
              <label for="ssidManual">SSID</label>
              <input id="ssidManual" autocomplete="off" placeholder="WLAN-Name">
            </div>
            <div class="field">
              <label for="password">WLAN-Passwort</label>
              <input id="password" type="password" autocomplete="current-password" placeholder="Passwort des WLANs">
            </div>
            <div class="actions">
              <button class="primary" id="connectBtn" type="button">Verbinden</button>
              <button class="secondary" id="scanBtn" type="button">Neu scannen</button>
            </div>
            <button class="danger" id="forgetBtn" type="button">Gespeichertes WLAN entfernen</button>
            <div class="notice" id="wifiMessage"></div>
          </div>

          <div class="panel wifi-panel">
            <div>
              <div class="panel-label">Akku</div>
              <h2>Spannung kalibrieren</h2>
            </div>
            <p class="section-intro">Miss den vollständig geladenen Akku mit einem Multimeter und trage die reale Spannung ein.</p>
            <div class="battery-visual" aria-label="Akku">
              <div class="battery-shell" aria-hidden="true"><div class="battery-level"></div></div>
              <div class="battery-copy">
                <b id="batteryLarge">--</b>
                <span id="batteryDetail">Spannung und geschätzte Restladung.</span>
              </div>
            </div>
            <div class="battery-calibration">
              <div class="field">
                <label for="batteryActualVoltage">Reale Akkuspannung</label>
                <input id="batteryActualVoltage" type="number" min="3.9" max="4.35" step="0.01" inputmode="decimal" placeholder="4.18">
              </div>
              <button class="secondary" id="batteryCalibrateBtn" type="button">Kalibrieren</button>
              <button class="danger" id="batteryCalResetBtn" type="button">Zurücksetzen</button>
            </div>
            <div class="notice" id="batteryCalMessage"></div>
          </div>
        </div>
      </section>

      <section class="dashboard-view" data-view="mqtt">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Automatisierung</p>
            <h1>MQTT &amp; Batteriebetrieb</h1>
            <p>Lege Broker, Messintervall und Home-Assistant-Anbindung fest und starte anschließend den energiesparenden Messbetrieb.</p>
          </div>
        </header>

        <div class="view-grid single">
          <div class="panel mqtt-panel">
            <div>
              <div class="panel-label">MQTT</div>
              <h2>Broker und Messzyklus</h2>
            </div>
            <div class="settings-grid">
              <div class="field">
                <label for="mqttHost">Broker</label>
                <input id="mqttHost" autocomplete="off" placeholder="homeassistant.local">
              </div>
              <div class="field">
                <label for="mqttPort">Port</label>
                <input id="mqttPort" type="number" min="1" max="65535" step="1" inputmode="numeric" placeholder="1883">
              </div>
              <div class="field">
                <label for="mqttUser">Benutzername</label>
                <input id="mqttUser" autocomplete="username" placeholder="MQTT-Benutzername">
              </div>
              <div class="field">
                <label for="mqttPassword">Passwort</label>
                <input id="mqttPassword" type="password" autocomplete="current-password" placeholder="Unverändert lassen">
              </div>
              <div class="field">
                <label for="mqttTopic">Topic-Basis</label>
                <input id="mqttTopic" autocomplete="off" placeholder="sensor-station/esp32ss_...">
              </div>
              <div class="field">
                <label for="mqttStateTopic">JSON-State-Topic</label>
                <input id="mqttStateTopic" autocomplete="off" readonly aria-readonly="true">
                <span class="help">Offener MQTT-Vertrag Version 1 für Home Assistant, Node-RED, openHAB, ioBroker und eigene Anwendungen.</span>
              </div>
              <div class="field">
                <label for="mqttMetaTopic">Metadaten-Topic</label>
                <input id="mqttMetaTopic" autocomplete="off" readonly aria-readonly="true">
                <span class="help">Enthält retained Geräte-, Schema- und Fähigkeitsinformationen.</span>
              </div>
              <div class="field">
                <label for="mqttClient">Technische MQTT-ID</label>
                <input id="mqttClient" autocomplete="off" readonly aria-readonly="true">
                <span class="help">Wird automatisch aus der Gerätehardware erzeugt und bleibt unverändert.</span>
              </div>
              <div class="field">
                <label for="intervalSec">Messintervall</label>
                <input id="intervalSec" type="number" min="60" max="86400" step="60" inputmode="numeric" placeholder="900">
              </div>
              <label class="check-row" for="haDiscovery"><input id="haDiscovery" type="checkbox">Home Assistant Discovery</label>
              <div class="field">
                <label class="check-row" for="mqttRetain"><input id="mqttRetain" type="checkbox">Messwerte im Broker behalten (erweitert)</label>
                <span class="help">Standard: aus. Retained Messwerte können nach einem Broker- oder Home-Assistant-Neustart vorübergehend veraltet erscheinen.</span>
              </div>
              <label class="check-row" for="mqttPasswordClear"><input id="mqttPasswordClear" type="checkbox">MQTT-Passwort entfernen</label>
            </div>
            <div class="settings-divider"></div>
            <div>
              <div class="panel-label">Batteriebetrieb</div>
              <h2>Laufzeitmodell</h2>
            </div>
            <div class="settings-grid">
              <div class="field">
                <label for="batteryCapacityMah">Akkukapazität</label>
                <div class="unit-input"><input id="batteryCapacityMah" type="number" min="50" max="10000" step="10" inputmode="decimal" placeholder="500"><span>mAh</span></div>
              </div>
              <div class="field">
                <label for="batteryUsablePercent">Nutzbar</label>
                <div class="unit-input"><input id="batteryUsablePercent" type="number" min="40" max="100" step="1" inputmode="decimal" placeholder="85"><span>%</span></div>
              </div>
              <div class="field">
                <label for="estimatedActiveCurrentMa">Wachstrom</label>
                <div class="unit-input"><input id="estimatedActiveCurrentMa" type="number" min="20" max="500" step="1" inputmode="decimal" placeholder="140"><span>mA</span></div>
              </div>
              <div class="field">
                <label for="estimatedActiveSeconds">Wachzeit pro Messung</label>
                <div class="unit-input"><input id="estimatedActiveSeconds" type="number" min="1" max="120" step="0.5" inputmode="decimal" placeholder="2"><span>s</span></div>
              </div>
              <div class="field">
                <label for="estimatedSleepCurrentMa">Deep-Sleep-Strom</label>
                <div class="unit-input"><input id="estimatedSleepCurrentMa" type="number" min="0.01" max="20" step="0.01" inputmode="decimal" placeholder="0.26"><span>mA</span></div>
              </div>
            </div>
            <div class="estimate-strip">
              <div><span>Geschätzte Laufzeit</span><b id="batteryEstimate">--</b></div>
              <div><span>Intervall</span><b id="intervalLabel">--</b></div>
              <div><span>Nutzbare Kapazität</span><b id="capacityLabel">425 mAh</b></div>
              <div><span>Ø Strom</span><b id="averageCurrentLabel">--</b></div>
              <div><span>Modus</span><b id="powerModeLabel">Setup</b></div>
            </div>
            <div class="actions mode-actions">
              <button class="primary" id="settingsSaveBtn" type="button">Speichern</button>
              <button class="secondary" id="mqttTestBtn" type="button">MQTT testen</button>
              <button class="primary" id="powerStartBtn" type="button">Betrieb starten</button>
              <button class="danger" id="powerStopBtn" type="button">Betrieb stoppen</button>
            </div>
            <div class="notice" id="settingsMessage"></div>
          </div>
        </div>
      </section>

      <section class="dashboard-view" data-view="firmware">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Systemsoftware</p>
            <h1>Firmware aktualisieren</h1>
            <p>Installiere eine neue Firmware direkt über das Netzwerk. Die Station startet nach einem erfolgreichen Update automatisch neu.</p>
          </div>
        </header>

        <div class="view-grid single">
          <div class="panel update-panel">
            <div>
              <div class="panel-label">OTA-Update</div>
              <h2>Firmware-Datei übertragen</h2>
            </div>
            <div class="status-grid">
              <div class="status-row"><span>Version</span><b id="firmwareVersion">--</b></div>
              <div class="status-row"><span>Firmwaregröße</span><b id="firmwareSize">--</b></div>
              <div class="status-row"><span>Freie OTA-Reserve</span><b id="otaSpace">--</b></div>
              <div class="status-row"><span>Aktiver OTA-Slot</span><b id="otaActiveSlot">--</b></div>
            </div>
            <div class="update-form">
              <div class="field">
                <label for="firmwareFile">Firmware-Datei</label>
                <input id="firmwareFile" type="file" accept=".bin,application/octet-stream">
              </div>
              <div class="field">
                <label for="otaPassword">Loginpasswort</label>
                <input id="otaPassword" type="password" autocomplete="current-password" placeholder="Optional, wenn bereits angemeldet">
              </div>
              <button class="primary" id="updateBtn" type="button">Update starten</button>
            </div>
            <div class="progress-wrap">
              <progress id="updateProgress" value="0" max="100"></progress>
              <div class="notice" id="updateMessage"></div>
            </div>
          </div>
        </div>
      </section>

      <section class="dashboard-view" data-view="device-settings">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Hardware &amp; Energie</p>
            <h1>Geräteeinstellungen</h1>
            <p>Konfiguriere Sensor, Funkleistung, automatischen Bereitschaftsschlaf und die sparsame Statusanzeige.</p>
          </div>
        </header>

        <div class="view-grid single">
          <div class="panel hardware-panel">
            <div>
              <div class="panel-label">Sensor &amp; Funk</div>
              <h2>Hardwareprofil</h2>
            </div>
            <div class="settings-grid">
              <div class="field">
                <label for="hardwareSensorType">Sensortyp</label>
                <select id="hardwareSensorType">
                  <option value="sht45">Sensirion SHT45</option>
                  <option value="lm75">LM75 Temperatursensor</option>
                </select>
              </div>
              <div class="field">
                <label for="hardwareSensorAddress">I²C-Adresse</label>
                <input id="hardwareSensorAddress" autocomplete="off" autocapitalize="none" placeholder="0x44">
              </div>
              <div class="field">
                <label for="wifiTxPower">WLAN-Sendeleistung</label>
                <select id="wifiTxPower">
                  <option value="-4">-1 dBm · minimal</option>
                  <option value="8">2 dBm</option>
                  <option value="20">5 dBm</option>
                  <option value="28">7 dBm</option>
                  <option value="34">8,5 dBm</option>
                  <option value="44">11 dBm</option>
                  <option value="52">13 dBm</option>
                  <option value="60">15 dBm</option>
                  <option value="68">17 dBm</option>
                  <option value="78">19,5 dBm · maximale Reichweite</option>
                </select>
              </div>
            </div>
            <div class="hardware-note" id="sensorAddressHint">
              Der SHT45 verwendet fest die Adresse 0x44. Eine andere Adresse sollte nur zu Diagnosezwecken eingetragen werden.
            </div>
            <div class="hardware-note" id="i2cScanResult">I²C-Suche noch nicht ausgeführt.</div>
            <p class="section-intro">Die neue WLAN-Sendeleistung wird sofort aktiv. Reduziere sie schrittweise; bei einer zu niedrigen Einstellung kann die Verbindung abbrechen.</p>
            <div class="settings-divider"></div>
            <div>
              <div class="panel-label">Energie &amp; Anzeige</div>
              <h2>Bereitschaftsmodus</h2>
            </div>
            <div class="settings-grid">
              <div class="field">
                <label for="idleSleepMinutes">Schlafmodus bei Inaktivität</label>
                <select id="idleSleepMinutes">
                  <option value="0">Deaktiviert</option>
                  <option value="5">Nach 5 Minuten</option>
                  <option value="15">Nach 15 Minuten</option>
                  <option value="30">Nach 30 Minuten</option>
                  <option value="60">Nach 1 Stunde</option>
                  <option value="120">Nach 2 Stunden</option>
                  <option value="360">Nach 6 Stunden</option>
                  <option value="1440">Nach 24 Stunden</option>
                </select>
              </div>
              <label class="check-row" for="statusLedEnabled"><input id="statusLedEnabled" type="checkbox">Status-LED im Messbetrieb</label>
              <div class="field">
                <label for="statusLedDurationSeconds">Maximale Leuchtdauer im Messbetrieb</label>
                <select id="statusLedDurationSeconds">
                  <option value="1">1 Sekunde</option>
                  <option value="3">3 Sekunden</option>
                  <option value="5">5 Sekunden</option>
                  <option value="10">10 Sekunden</option>
                </select>
              </div>
            </div>
            <div class="hardware-note">
              Ohne Webseitenanfragen und ohne verbundenes Gerät am Setup-WLAN schaltet die Station nach dieser Zeit WLAN und Access Point ab und wechselt in Deep-Sleep. Sie wacht anschließend nur durch Reset oder erneutes Einschalten auf.
              Im Setup-Modus blinkt die LED ohne WLAN-Verbindung und leuchtet bei erfolgreicher Verbindung dauerhaft. Die LED-Einstellungen oben gelten ausschließlich für den energiesparenden Messbetrieb.
            </div>
            <div class="hardware-status">
              <div class="status-row"><span>Aktiver Sensor</span><b id="hardwareSensorState">--</b></div>
              <div class="status-row"><span>Aktive Adresse</span><b id="hardwareAddressState">--</b></div>
              <div class="status-row"><span>Funkleistung</span><b id="hardwarePowerState">--</b></div>
              <div class="status-row"><span>Bereitschaft</span><b id="idleSleepState">--</b></div>
              <div class="status-row"><span>Status-LED</span><b id="statusLedState">--</b></div>
            </div>
            <div class="actions">
              <button class="secondary" id="sensorDefaultAddressBtn" type="button">Standardadresse einsetzen</button>
              <button class="secondary" id="i2cScanBtn" type="button">I²C suchen</button>
              <button class="secondary" id="statusLedTestBtn" type="button">LED testen</button>
              <button class="primary" id="hardwareSaveBtn" type="button">Einstellungen speichern</button>
            </div>
            <div class="notice" id="hardwareMessage"></div>
          </div>
        </div>
      </section>

      <section class="dashboard-view" data-view="access">
        <header class="view-header">
          <div>
            <p class="view-eyebrow">Sicherheit &amp; Wartung</p>
            <h1>Zugriff verwalten</h1>
            <p>Melde dich einmal an, um geschützte Änderungen auszuführen oder die Station vollständig zurückzusetzen.</p>
          </div>
        </header>

        <div class="view-grid">
          <div class="panel access-panel">
            <div>
              <div class="panel-label">Zugriff</div>
              <h2>Login</h2>
            </div>
            <p class="section-intro">Nach dem Login werden geschützte Aktionen automatisch autorisiert. Du kannst dich hier wieder abmelden.</p>
            <div class="access-grid">
              <div class="field">
                <label>Status</label>
                <input id="adminPassword" type="hidden">
                <input id="loginStatusText" value="Nicht angemeldet" disabled>
              </div>
              <button class="secondary" id="logoutBtn" type="button">Abmelden</button>
              <div class="notice" id="adminMessage">Trage hier das Passwort aus der Ersteinrichtung ein.</div>
            </div>
          </div>

          <div class="panel maintenance-panel">
            <div>
              <div class="panel-label">Wartung</div>
              <h2>Werkseinstellungen</h2>
            </div>
            <p class="section-intro">Löscht WLAN, MQTT, Kalibrierung und sichtbare Gerätenamen. Die technische Home-Assistant-ID bleibt erhalten, damit vorhandene Entitäten wiederverwendet werden können.</p>
            <div class="maintenance-actions">
              <div class="field">
                <label for="factoryResetConfirm">Bestätigung</label>
                <input id="factoryResetConfirm" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="RESET">
              </div>
              <button class="danger" id="factoryResetBtn" type="button" disabled>Gerät zurücksetzen</button>
            </div>
            <div class="notice" id="factoryResetMessage"></div>
          </div>

          <div class="panel device-info-panel">
            <div>
              <div class="panel-label">Diagnose</div>
              <h2>Geräteinformationen</h2>
            </div>
            <p class="section-intro">Technische Kennwerte zur eindeutigen Zuordnung und zur Beurteilung der verfügbaren Ressourcen.</p>
            <div class="device-info-grid">
              <div class="device-info-item"><span>Geräte-ID</span><b id="infoChipId">--</b></div>
              <div class="device-info-item"><span>WLAN-MAC-Adresse</span><b id="infoMac">--</b></div>
              <div class="device-info-item"><span>Hostname</span><b id="infoHostname">--</b></div>
              <div class="device-info-item"><span>Prozessor</span><b id="infoProcessor">--</b></div>
              <div class="device-info-item"><span>Firmware-Version</span><b id="infoVersion">--</b></div>
              <div class="device-info-item"><span>Firmware-Build</span><b id="infoBuild">--</b></div>
              <div class="device-info-item"><span>Minimal freier RAM</span><b id="infoMinHeap">--</b></div>
              <div class="device-info-item"><span>Freier OTA-Speicher</span><b id="infoOtaFree">--</b></div>
              <div class="device-info-item"><span>Laufzeit</span><b id="infoUptime">--</b></div>
              <div class="device-info-item"><span>Letzter Messzyklus</span><b id="infoLastCycle">--</b></div>
              <div class="device-info-item"><span>Zyklen erfolgreich / fehlerhaft</span><b id="infoCycleTotals">--</b></div>
              <div class="device-info-item"><span>Letzter Zyklusfehler</span><b id="infoCycleError">--</b></div>
              <div class="device-info-item"><span>Konfigurationsspeicher</span><b id="infoConfigStore">--</b></div>
            </div>
            <div class="resource-grid">
              <div>
                <div class="resource-head"><b>Heap-RAM</b><span id="ramUsageLabel">--</span></div>
                <div class="resource-track"><i id="ramUsageBar"></i></div>
                <div class="resource-foot">Dynamischer Arbeitsspeicher der laufenden Firmware.</div>
              </div>
              <div>
                <div class="resource-head"><b>Flash</b><span id="flashUsageLabel">--</span></div>
                <div class="resource-track flash"><i id="flashUsageBar"></i></div>
                <div class="resource-foot">Firmwaregröße im Verhältnis zum gesamten Flash-Chip.</div>
              </div>
            </div>
          </div>

          <div class="panel debug-panel">
            <div class="debug-header">
              <div>
                <div class="panel-label">Entwicklung</div>
                <h2>Debug-Protokoll</h2>
              </div>
              <label class="debug-toggle" for="debugEnabled">
                <input id="debugEnabled" type="checkbox">
                Serielle Firmware-Ausgabe anzeigen
              </label>
            </div>
            <p class="section-intro">Zeigt Firmwaremeldungen zu WLAN, mDNS, MQTT, Energiesparmodus und OTA. Bootloader-Ausgaben vor dem Firmwarestart sind nicht enthalten.</p>
            <div class="debug-content" id="debugContent" hidden>
              <div class="debug-tools">
                <span id="debugStatus">Protokoll wird geladen...</span>
                <button class="secondary" id="debugClearBtn" type="button">Protokoll löschen</button>
              </div>
              <pre class="debug-console" id="debugOutput">Noch keine Meldungen.</pre>
            </div>
          </div>
        </div>
      </section>
    </main>
  </div>

  <script>
    const $ = (id) => document.getElementById(id);
    const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
    const ADMIN_PASSWORD_KEY = "sht45AdminPassword";
    const ADMIN_SESSION_KEY = "sht45LoginPassword";
    let estimationModel = {
      capacityMah: 500,
      usablePercent: 85,
      activeCurrentMa: 140,
      activeSeconds: 2,
      sleepCurrentMa: 0.26
    };
    let debugTimer = null;
    let lowPowerStartInProgress = false;
    let factoryResetInProgress = false;
    let adminSessionPassword = "";

    const viewNames = {
      overview: "Übersicht",
      network: "Netzwerk & Akku",
      mqtt: "MQTT & Betrieb",
      firmware: "Firmware",
      "device-settings": "Einstellungen",
      access: "Zugriff"
    };

    function closeMobileMenu() {
      document.body.classList.remove("menu-open");
    }

    function showDashboardView(name, updateHash = true) {
      const target = viewNames[name] ? name : "overview";
      document.querySelectorAll("[data-view]").forEach((view) => {
        view.classList.toggle("active", view.dataset.view === target);
      });
      document.querySelectorAll("[data-view-target]").forEach((button) => {
        button.classList.toggle("active", button.dataset.viewTarget === target);
      });
      $("mobileViewName").textContent = viewNames[target];
      document.title = viewNames[target] + " | " + ($("deviceTitle").textContent || "Sensor Station");
      if (updateHash && window.location.hash !== "#" + target) {
        history.replaceState(null, "", "#" + target);
      }
      closeMobileMenu();
      window.scrollTo(0, 0);
    }

    function currentAdminPassword() {
      return adminSessionPassword || "";
    }

    function setLoginNotice(text, tone) {
      const el = $("loginMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function storageGet(storage, key) {
      try {
        return storage.getItem(key) || "";
      } catch (_) {
        return "";
      }
    }

    function storageSet(storage, key, value) {
      try {
        storage.setItem(key, value);
      } catch (_) {}
    }

    function storageRemove(storage, key) {
      try {
        storage.removeItem(key);
      } catch (_) {}
    }

    function authOptions(options = {}, password = currentAdminPassword()) {
      const headers = { ...(options.headers || {}) };
      if (password) headers.Authorization = "Bearer " + password;
      return { ...options, headers };
    }

    function authFetch(url, options = {}, password = currentAdminPassword()) {
      return fetch(url, authOptions(options, password));
    }

    function addAdminPassword(body) {
      body.set("adminPassword", currentAdminPassword());
      return body;
    }

    async function fetchJsonWithTimeout(url, options = {}, timeoutMs = 8000) {
      const controller = new AbortController();
      const timeout = setTimeout(() => controller.abort(), timeoutMs);
      try {
        const res = await authFetch(url, { ...options, signal: controller.signal });
        const data = await res.json();
        return { res, data };
      } catch (error) {
        if (error && error.name === "AbortError") {
          throw new Error("Die Station antwortet nicht rechtzeitig.");
        }
        throw error;
      } finally {
        clearTimeout(timeout);
      }
    }

    function setAdminNotice(text, tone) {
      const el = $("adminMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setLoggedIn(password, remember) {
      adminSessionPassword = password;
      $("adminPassword").value = password;
      $("loginPassword").value = "";
      $("loginStatusText").value = remember ? "Angemeldet und gemerkt" : "Angemeldet";
      storageSet(sessionStorage, ADMIN_SESSION_KEY, password);
      if (remember) {
        storageSet(localStorage, ADMIN_PASSWORD_KEY, password);
      } else {
        storageRemove(localStorage, ADMIN_PASSWORD_KEY);
      }
      document.body.classList.remove("login-required");
      document.body.classList.add("logged-in");
      setAdminNotice("Du bist angemeldet.", "good");
      setLoginNotice("", "");
    }

    function showLogin(message = "", tone = "") {
      adminSessionPassword = "";
      $("adminPassword").value = "";
      $("loginStatusText").value = "Nicht angemeldet";
      storageRemove(sessionStorage, ADMIN_SESSION_KEY);
      document.body.classList.add("login-required");
      document.body.classList.remove("logged-in");
      if (message) setLoginNotice(message, tone);
      setAdminNotice("Bitte zuerst anmelden.", "bad");
      setTimeout(() => $("loginPassword").focus(), 50);
    }

    async function loginWithPassword(password, remember, silent = false) {
      const value = String(password || "");
      if (!value) {
        if (!silent) setLoginNotice("Bitte Passwort eingeben.", "bad");
        return false;
      }

      $("loginBtn").disabled = true;
      if (!silent) setLoginNotice("Login wird geprüft...", "");
      try {
        const body = new URLSearchParams({ adminPassword: value });
        const res = await fetch("/api/auth/check", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body,
          cache: "no-store"
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Login fehlgeschlagen.");
        setLoggedIn(value, remember);
        return true;
      } catch (error) {
        if (remember) storageRemove(localStorage, ADMIN_PASSWORD_KEY);
        if (!silent) setLoginNotice(error.message || "Login fehlgeschlagen.", "bad");
        showLogin(silent ? "Bitte anmelden." : ($("loginMessage").textContent || "Login fehlgeschlagen."), silent ? "" : "bad");
        return false;
      } finally {
        $("loginBtn").disabled = false;
      }
    }

    async function handleLoginSubmit(event) {
      event.preventDefault();
      await loginWithPassword($("loginPassword").value, $("rememberLogin").checked, false);
    }

    function logout() {
      storageRemove(localStorage, ADMIN_PASSWORD_KEY);
      if (debugTimer) clearInterval(debugTimer);
      debugTimer = null;
      $("debugEnabled").checked = false;
      $("debugContent").hidden = true;
      showLogin("Du wurdest abgemeldet.", "");
    }

    async function restoreLogin() {
      const sessionPassword = storageGet(sessionStorage, ADMIN_SESSION_KEY);
      const rememberedPassword = storageGet(localStorage, ADMIN_PASSWORD_KEY);
      if (sessionPassword) {
        const remembered = rememberedPassword === sessionPassword;
        $("rememberLogin").checked = remembered;
        await loginWithPassword(sessionPassword, remembered, true);
        return;
      }
      if (rememberedPassword) {
        $("rememberLogin").checked = true;
        await loginWithPassword(rememberedPassword, true, true);
        return;
      }
      showLogin("Bitte anmelden.", "");
    }

    function requireAdminInput(setter) {
      if (currentAdminPassword()) {
        setAdminNotice("Du bist angemeldet.", "good");
        return true;
      }

      if (setter) setter("Bitte zuerst anmelden.", "bad");
      showLogin("Bitte zuerst anmelden.", "bad");
      return false;
    }

    function clamp(value, min, max) {
      return Math.min(max, Math.max(min, value));
    }

    function numberValue(value) {
      return typeof value === "number" && Number.isFinite(value);
    }

    function fmt(value, digits, suffix) {
      if (!numberValue(value)) return "--";
      return value.toFixed(digits) + suffix;
    }

    function inputNumber(value, digits = 2) {
      if (!numberValue(value)) return "";
      return Number(value.toFixed(digits)).toString();
    }

    function decimalInputValue(id) {
      const raw = String($(id).value || "").replace(",", ".").trim();
      if (!raw) return null;
      const value = Number(raw);
      return Number.isFinite(value) ? value : null;
    }

    function formatUptime(seconds) {
      if (!numberValue(seconds)) return "--";
      const days = Math.floor(seconds / 86400);
      const hours = Math.floor((seconds % 86400) / 3600);
      const minutes = Math.floor((seconds % 3600) / 60);
      if (days > 0) return days + " d " + hours + " h";
      if (hours > 0) return hours + " h " + minutes + " min";
      return minutes + " min";
    }

    function formatBytes(bytes) {
      if (!numberValue(bytes)) return "--";
      if (bytes < 1024) return bytes + " B";
      const kb = bytes / 1024;
      if (kb < 1024) return kb.toFixed(1) + " KB";
      return (kb / 1024).toFixed(2) + " MB";
    }

    function formatInterval(seconds) {
      if (!numberValue(seconds)) return "--";
      if (seconds < 3600) return Math.round(seconds / 60) + " min";
      const hours = seconds / 3600;
      if (hours < 24) return hours.toFixed(hours < 10 ? 1 : 0) + " h";
      return (hours / 24).toFixed(1) + " d";
    }

    function estimateDaysForInterval(seconds) {
      const cycleSeconds = Math.max(seconds, estimationModel.activeSeconds + 1);
      const activeHours = estimationModel.activeSeconds / 3600;
      const sleepHours = Math.max(0, cycleSeconds - estimationModel.activeSeconds) / 3600;
      const mahPerCycle = estimationModel.activeCurrentMa * activeHours + estimationModel.sleepCurrentMa * sleepHours;
      if (!mahPerCycle) return null;
      const cycles = usableCapacityMah() / mahPerCycle;
      return cycles * cycleSeconds / 86400;
    }

    function usableCapacityMah() {
      return estimationModel.capacityMah * estimationModel.usablePercent / 100;
    }

    function averageCurrentForInterval(seconds) {
      const cycleSeconds = Math.max(seconds, estimationModel.activeSeconds + 1);
      const activeSeconds = Math.min(estimationModel.activeSeconds, cycleSeconds);
      const sleepSeconds = Math.max(0, cycleSeconds - activeSeconds);
      return ((estimationModel.activeCurrentMa * activeSeconds) + (estimationModel.sleepCurrentMa * sleepSeconds)) / cycleSeconds;
    }

    function formatCurrent(value) {
      if (!numberValue(value)) return "--";
      if (value < 10) return value.toFixed(2) + " mA";
      return value.toFixed(1) + " mA";
    }

    function formatDays(days) {
      if (!numberValue(days)) return "--";
      if (days < 14) return days.toFixed(1) + " Tage";
      return (days / 7).toFixed(1) + " Wochen";
    }

    function setNotice(text, tone) {
      const el = $("wifiMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setSettingsNotice(text, tone) {
      const el = $("settingsMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setBatteryCalNotice(text, tone) {
      const el = $("batteryCalMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setUpdateNotice(text, tone) {
      const el = $("updateMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setFactoryResetNotice(text, tone) {
      const el = $("factoryResetMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function setBadge(el, ok, text) {
      el.textContent = text;
      el.className = "badge " + (ok ? "ok" : "warn");
    }

    function renderStatus(data) {
      const sensor = data.sensor || {};
      const battery = data.battery || {};
      const wifi = data.wifi || {};
      const device = data.device || {};
      const reliability = data.reliability || {};
      const configuration = data.configuration || {};
      const supportsHumidity = sensor.supportsHumidity !== false;

      const displayName = device.name || "Sensor Station";
      const localAddress = device.mdnsName ? device.mdnsName + ".local" : "";
      $("deviceTitle").textContent = displayName;
      $("mobileDeviceTitle").textContent = displayName;
      $("deviceLine").textContent = localAddress || "ESP32 Feather";
      const activeView = document.querySelector("[data-view].active");
      const activeName = activeView ? viewNames[activeView.dataset.view] : "Übersicht";
      document.title = activeName + " | " + displayName;
      document.body.classList.toggle("sensor-lm75", !supportsHumidity);
      $("sensorSummary").textContent = supportsHumidity
        ? "Temperatur, Luftfeuchte, Taupunkt und Akkustand werden direkt vom Sensor gelesen."
        : "Temperatur und Akkustand werden direkt vom LM75 und dem ESP32 gelesen.";
      $("temperature").textContent = fmt(sensor.temperatureC, 1, " \u00B0C");
      $("temperatureSub").textContent = (sensor.model || "Sensor") + (numberValue(sensor.temperatureF) ? " · " + fmt(sensor.temperatureF, 1, " \u00B0F") : "");
      $("humidity").textContent = fmt(sensor.humidity, 1, " %");
      $("humiditySub").textContent = numberValue(sensor.dewPointC) ? "Taupunkt " + fmt(sensor.dewPointC, 1, " \u00B0C") : "SHT45";
      $("battery").textContent = fmt(battery.percent, 1, " %");
      $("batterySub").textContent = fmt(battery.voltage, 2, " V");
      $("batteryLarge").textContent = fmt(battery.percent, 1, " %");
      $("batteryDetail").textContent = fmt(battery.voltage, 2, " V") + " - ADC " + fmt(battery.rawVoltage, 2, " V") + " - Vollpunkt " + fmt(battery.fullVoltage, 2, " V") + " - Faktor " + fmt(battery.calibrationFactor, 4, "") + " - " + (battery.state || "unbekannt");
      $("network").textContent = wifi.stationConnected ? "Online" : "Setup";
      $("networkSub").textContent = wifi.stationConnected ? (wifi.stationSsid || "WLAN") : (wifi.apSsid || "Access Point");

      $("dewPoint").textContent = fmt(sensor.dewPointC, 1, " \u00B0C");
      $("signal").textContent = numberValue(wifi.rssi) ? wifi.rssi + " dBm" : "--";
      $("stationIp").textContent = wifi.stationIp || "--";
      $("mdnsUrl").textContent = device.mdnsUrl || "--";
      $("apIp").textContent = wifi.apIp || "192.168.4.1";
      $("uptime").textContent = formatUptime(device.uptimeSeconds);
      $("sensorState").textContent = sensor.ok ? (sensor.model || "Sensor") + " bereit" : (sensor.message || "Nicht erreichbar");
      $("firmwareVersion").textContent = device.version || "--";
      $("firmwareSize").textContent = formatBytes(device.sketchSize);
      $("otaSpace").textContent = formatBytes(device.otaHeadroom);
      $("otaActiveSlot").textContent = device.otaRunningSlot || "--";
      $("infoChipId").textContent = device.id || "--";
      $("infoMac").textContent = device.macAddress || "--";
      $("infoHostname").textContent = device.mdnsName ? device.mdnsName + ".local" : (device.hostname || "--");
      $("infoProcessor").textContent = device.chipModel ? device.chipModel + " · " + (device.cpuFreqMHz || "--") + " MHz" : "--";
      $("infoVersion").textContent = device.version || "--";
      $("infoBuild").textContent = device.build || "--";
      $("infoMinHeap").textContent = formatBytes(device.minFreeHeap);
      $("infoOtaFree").textContent = formatBytes(device.otaHeadroom);
      $("infoUptime").textContent = formatUptime(device.uptimeSeconds);
      $("infoLastCycle").textContent = reliability.lastResult === "success"
        ? "Erfolgreich · " + (reliability.lastAwakeMs || 0) + " ms"
        : (reliability.lastResult === "error" ? "Fehlgeschlagen · " + (reliability.lastAwakeMs || 0) + " ms" : "Noch kein Batteriezyklus");
      $("infoCycleTotals").textContent = (reliability.successfulCycles || 0) + " / " + (reliability.failedCycles || 0);
      $("infoCycleError").textContent = reliability.lastError && reliability.lastError !== "none" ? reliability.lastError : "Kein Fehler";
      $("infoConfigStore").textContent = configuration.schemaVersion
        ? "v" + configuration.schemaVersion + " · Slot " + (configuration.activeSlot || "--") + " · Generation " + (configuration.generation || 0)
        : "Noch nicht initialisiert";

      const heapTotal = numberValue(device.heapSize) ? device.heapSize : 0;
      const heapFree = numberValue(device.freeHeap) ? device.freeHeap : 0;
      const heapUsed = Math.max(0, heapTotal - heapFree);
      const heapPercent = heapTotal > 0 ? clamp((heapUsed / heapTotal) * 100, 0, 100) : 0;
      $("ramUsageLabel").textContent = heapTotal > 0 ? formatBytes(heapUsed) + " von " + formatBytes(heapTotal) : "--";
      $("ramUsageBar").style.width = heapPercent + "%";

      const flashTotal = numberValue(device.flashChipSize) ? device.flashChipSize : 0;
      const flashUsed = numberValue(device.sketchSize) ? device.sketchSize : 0;
      const flashPercent = flashTotal > 0 ? clamp((flashUsed / flashTotal) * 100, 0, 100) : 0;
      $("flashUsageLabel").textContent = flashTotal > 0 ? formatBytes(flashUsed) + " von " + formatBytes(flashTotal) : "--";
      $("flashUsageBar").style.width = flashPercent + "%";

      const humidity = numberValue(sensor.humidity) ? clamp(sensor.humidity, 0, 100) : 0;
      document.documentElement.style.setProperty("--humidity-fill", humidity + "%");
      $("humidityBarLabel").textContent = fmt(sensor.humidity, 1, " %");

      const percent = numberValue(battery.percent) ? clamp(battery.percent, 0, 100) : 0;
      document.documentElement.style.setProperty("--battery-fill", percent + "%");

      setBadge($("stationBadge"), wifi.stationConnected, wifi.stationConnected ? "WLAN verbunden" : "WLAN Setup");
      setBadge($("apBadge"), true, localAddress || wifi.apSsid || "Setup aktiv");
      $("updated").textContent = "Aktualisiert " + new Date().toLocaleTimeString();
    }

    function setDebugStatus(text, tone) {
      const el = $("debugStatus");
      el.textContent = text || "";
      el.className = tone === "bad" ? "notice bad" : (tone === "good" ? "notice good" : "");
    }

    async function loadDebugLog() {
      if (!$("debugEnabled").checked) return;
      try {
        const res = await authFetch("/api/debug/log", { cache: "no-store" });
        const text = await res.text();
        if (!res.ok) {
          let message = "Debug-Protokoll konnte nicht geladen werden.";
          try {
            message = JSON.parse(text).message || message;
          } catch (error) {}
          throw new Error(message);
        }
        $("debugOutput").textContent = text.trim() || "Noch keine Meldungen.";
        $("debugOutput").scrollTop = $("debugOutput").scrollHeight;
        setDebugStatus("Zuletzt aktualisiert " + new Date().toLocaleTimeString(), "good");
      } catch (error) {
        setDebugStatus(error.message || "Debug-Protokoll konnte nicht geladen werden.", "bad");
      }
    }

    async function toggleDebugLog() {
      if (!$("debugEnabled").checked) {
        $("debugContent").hidden = true;
        if (debugTimer) clearInterval(debugTimer);
        debugTimer = null;
        return;
      }

      if (!requireAdminInput((text, tone) => setDebugStatus(text, tone))) {
        $("debugEnabled").checked = false;
        return;
      }

      $("debugContent").hidden = false;
      await loadDebugLog();
      if (debugTimer) clearInterval(debugTimer);
      debugTimer = setInterval(loadDebugLog, 2000);
    }

    async function clearDebugLog() {
      if (!requireAdminInput((text, tone) => setDebugStatus(text, tone))) return;
      $("debugClearBtn").disabled = true;
      try {
        const res = await authFetch("/api/debug/clear", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Protokoll konnte nicht gelöscht werden.");
        $("debugOutput").textContent = "Noch keine Meldungen.";
        setDebugStatus("Debug-Protokoll gelöscht.", "good");
      } catch (error) {
        setDebugStatus(error.message || "Protokoll konnte nicht gelöscht werden.", "bad");
      } finally {
        $("debugClearBtn").disabled = false;
      }
    }

    function renderSettings(data) {
      const mqtt = data.mqtt || {};
      const power = data.power || {};
      $("mqttHost").value = mqtt.host || "";
      $("mqttPort").value = mqtt.port || 1883;
      $("mqttUser").value = mqtt.user || "";
      $("mqttTopic").value = mqtt.topic || "";
      $("mqttStateTopic").value = mqtt.stateTopic || ((mqtt.topic || "") + "/state");
      $("mqttMetaTopic").value = mqtt.metaTopic || ((mqtt.topic || "") + "/meta");
      $("mqttClient").value = mqtt.clientId || "";
      $("mqttPassword").value = "";
      $("mqttPasswordClear").checked = false;
      $("mqttRetain").checked = mqtt.retain === true;
      $("haDiscovery").checked = power.haDiscovery === undefined ? mqtt.haDiscovery !== false : mqtt.haDiscovery !== false;
      $("intervalSec").value = power.intervalSec || 900;
      $("powerModeLabel").textContent = power.lowPowerEnabled ? "Aktiv" : "Setup";
      if (!lowPowerStartInProgress) {
        $("powerStartBtn").disabled = false;
        $("powerStartBtn").textContent = "Betrieb starten";
      }
      if (numberValue(power.batteryCapacityMah)) estimationModel.capacityMah = power.batteryCapacityMah;
      if (numberValue(power.batteryUsablePercent)) estimationModel.usablePercent = power.batteryUsablePercent;
      if (numberValue(power.estimatedActiveCurrentMa)) estimationModel.activeCurrentMa = power.estimatedActiveCurrentMa;
      if (numberValue(power.estimatedActiveSeconds)) estimationModel.activeSeconds = power.estimatedActiveSeconds;
      if (numberValue(power.estimatedSleepCurrentMa)) estimationModel.sleepCurrentMa = power.estimatedSleepCurrentMa;
      $("batteryCapacityMah").value = inputNumber(estimationModel.capacityMah, 0);
      $("batteryUsablePercent").value = inputNumber(estimationModel.usablePercent, 0);
      $("estimatedActiveCurrentMa").value = inputNumber(estimationModel.activeCurrentMa, 1);
      $("estimatedActiveSeconds").value = inputNumber(estimationModel.activeSeconds, 1);
      $("estimatedSleepCurrentMa").value = inputNumber(estimationModel.sleepCurrentMa, 2);
      updateEstimatePreview();
    }

    function updateMqttDerivedTopics() {
      const base = $("mqttTopic").value.trim();
      $("mqttStateTopic").value = base ? base + "/state" : "";
      $("mqttMetaTopic").value = base ? base + "/meta" : "";
    }

    function setHardwareNotice(text, tone) {
      const el = $("hardwareMessage");
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function defaultAddressForSensor(type) {
      return type === "lm75" ? "0x48" : "0x44";
    }

    function updateSensorAddressHint(resetAddress = false) {
      const type = $("hardwareSensorType").value;
      if (resetAddress) $("hardwareSensorAddress").value = defaultAddressForSensor(type);
      if (type === "lm75") {
        $("sensorAddressHint").textContent = "Beim LM75 wird die Adresse über A0, A1 und A2 festgelegt. Üblich sind 0x48 bis 0x4F; ohne gesetzte Adresspins ist 0x48 der Standard.";
      } else {
        $("sensorAddressHint").textContent = "Der SHT45 verwendet fest die Adresse 0x44. Eine andere Adresse sollte nur zu Diagnosezwecken eingetragen werden.";
      }
    }

    function idleSleepLabel(minutes) {
      const value = Number(minutes || 0);
      if (!value) return "Deaktiviert";
      if (value < 60) return value + " Minuten";
      if (value === 60) return "1 Stunde";
      if (value % 60 === 0) return (value / 60) + " Stunden";
      return value + " Minuten";
    }

    function updateStatusLedControls() {
      const enabled = $("statusLedEnabled").checked;
      $("statusLedDurationSeconds").disabled = !enabled;
      $("statusLedTestBtn").disabled = !enabled;
    }

    function renderHardwareSettings(data) {
      $("hardwareSensorType").value = data.sensorType || "sht45";
      $("hardwareSensorAddress").value = data.sensorAddressHex || defaultAddressForSensor(data.sensorType);
      $("wifiTxPower").value = String(data.wifiTxPower === undefined ? 78 : data.wifiTxPower);
      $("idleSleepMinutes").value = String(data.idleSleepMinutes === undefined ? 30 : data.idleSleepMinutes);
      $("statusLedEnabled").checked = data.statusLedEnabled !== false;
      $("statusLedDurationSeconds").value = String(data.statusLedDurationSeconds || 3);
      $("hardwareSensorState").textContent = (data.sensorModel || "Sensor") + (data.sensorAvailable ? " bereit" : " nicht erreichbar");
      $("hardwareAddressState").textContent = data.sensorAddressHex || "--";
      $("hardwarePowerState").textContent = numberValue(data.wifiTxPowerDbm) ? data.wifiTxPowerDbm.toFixed(1).replace(".", ",") + " dBm" : "--";
      $("idleSleepState").textContent = idleSleepLabel(data.idleSleepMinutes);
      $("statusLedState").textContent = data.statusLedEnabled === false ? "Aus" : (data.statusLedDurationSeconds || 3) + " s";
      updateSensorAddressHint(false);
      updateStatusLedControls();
    }

    async function loadHardwareSettings() {
      try {
        const res = await fetch("/api/hardware", { cache: "no-store" });
        if (!res.ok) throw new Error("Hardwareeinstellungen konnten nicht geladen werden.");
        renderHardwareSettings(await res.json());
      } catch (error) {
        setHardwareNotice(error.message || "Hardwareeinstellungen konnten nicht geladen werden.", "bad");
      }
    }

    function renderI2cScan(data) {
      const result = $("i2cScanResult");
      const devices = data.devices || [];
      result.innerHTML = "";
      if (!devices.length) {
        result.textContent = "Keine I²C-Geräte gefunden. Prüfe 3V3, GND, SDA, SCL und Pull-ups.";
        return;
      }

      const intro = document.createElement("span");
      intro.textContent = "Gefunden: ";
      result.appendChild(intro);

      devices.forEach((device, index) => {
        if (index > 0) result.appendChild(document.createTextNode(" "));
        const button = document.createElement("button");
        button.type = "button";
        button.className = "text-button";
        button.textContent = device.hex + (device.selected ? " aktiv" : "");
        button.addEventListener("click", () => {
          $("hardwareSensorAddress").value = device.hex;
          setHardwareNotice("Adresse " + device.hex + " übernommen. Bitte anschließend speichern.", "");
        });
        result.appendChild(button);
      });
    }

    async function scanI2cBus() {
      if (!requireAdminInput(setHardwareNotice)) return;
      const button = $("i2cScanBtn");
      button.disabled = true;
      setHardwareNotice("I²C-Bus wird durchsucht...", "");
      try {
        const res = await authFetch("/api/i2c/scan", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "I²C-Suche fehlgeschlagen.");
        renderI2cScan(data);
        setHardwareNotice(data.count ? "I²C-Suche abgeschlossen." : "I²C-Suche abgeschlossen, kein Gerät gefunden.", data.count ? "good" : "bad");
      } catch (error) {
        setHardwareNotice(error.message || "I²C-Suche fehlgeschlagen.", "bad");
      } finally {
        button.disabled = false;
      }
    }

    async function saveHardwareSettings() {
      if (!requireAdminInput(setHardwareNotice)) return;
      $("hardwareSaveBtn").disabled = true;
      setHardwareNotice("Geräteeinstellungen werden gespeichert...", "");
      try {
        const body = addAdminPassword(new URLSearchParams({
          sensorType: $("hardwareSensorType").value,
          sensorAddress: $("hardwareSensorAddress").value.trim(),
          wifiTxPower: $("wifiTxPower").value,
          idleSleepMinutes: $("idleSleepMinutes").value,
          statusLedEnabled: $("statusLedEnabled").checked ? "1" : "0",
          statusLedDurationSeconds: $("statusLedDurationSeconds").value
        }));
        const res = await fetch("/api/hardware", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Speichern fehlgeschlagen.");
        setHardwareNotice(data.sensorAvailable ? "Geräteeinstellungen gespeichert. Sensor wurde erkannt." : "Gespeichert, aber der Sensor wurde an dieser Adresse nicht gefunden.", data.sensorAvailable ? "good" : "bad");
        await loadHardwareSettings();
        await refreshStatus();
      } catch (error) {
        setHardwareNotice(error.message || "Geräteeinstellungen konnten nicht gespeichert werden.", "bad");
      } finally {
        $("hardwareSaveBtn").disabled = false;
      }
    }

    async function testStatusLed() {
      if (!requireAdminInput(setHardwareNotice)) return;
      $("statusLedTestBtn").disabled = true;
      setHardwareNotice("Status-LED wird getestet...", "");
      try {
        const res = await fetch("/api/hardware/led-test", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body: addAdminPassword(new URLSearchParams({
            statusLedDurationSeconds: $("statusLedDurationSeconds").value
          }))
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "LED-Test fehlgeschlagen.");
        setHardwareNotice("Status-LED wurde für die eingestellte Dauer eingeschaltet.", "good");
      } catch (error) {
        setHardwareNotice(error.message || "Status-LED konnte nicht getestet werden.", "bad");
      } finally {
        updateStatusLedControls();
      }
    }

    function updateEstimatePreview() {
      const capacity = decimalInputValue("batteryCapacityMah");
      const usable = decimalInputValue("batteryUsablePercent");
      const activeCurrent = decimalInputValue("estimatedActiveCurrentMa");
      const activeSeconds = decimalInputValue("estimatedActiveSeconds");
      const sleepCurrent = decimalInputValue("estimatedSleepCurrentMa");
      if (capacity !== null) estimationModel.capacityMah = clamp(capacity, 50, 10000);
      if (usable !== null) estimationModel.usablePercent = clamp(usable, 40, 100);
      if (activeCurrent !== null) estimationModel.activeCurrentMa = clamp(activeCurrent, 20, 500);
      if (activeSeconds !== null) estimationModel.activeSeconds = clamp(activeSeconds, 1, 120);
      if (sleepCurrent !== null) estimationModel.sleepCurrentMa = clamp(sleepCurrent, 0.01, 20);
      const interval = Number($("intervalSec").value || 0);
      $("intervalLabel").textContent = formatInterval(interval);
      $("batteryEstimate").textContent = formatDays(estimateDaysForInterval(interval));
      $("capacityLabel").textContent = usableCapacityMah().toFixed(0) + " mAh";
      $("averageCurrentLabel").textContent = formatCurrent(averageCurrentForInterval(interval));
    }

    async function loadSettings() {
      try {
        const res = await fetch("/api/settings", { cache: "no-store" });
        if (!res.ok) throw new Error("settings " + res.status);
        renderSettings(await res.json());
      } catch (error) {
        setSettingsNotice("Einstellungen nicht geladen.", "bad");
      }
    }

    async function refreshStatus() {
      try {
        const res = await fetch("/api/status", { cache: "no-store" });
        if (!res.ok) throw new Error("status " + res.status);
        renderStatus(await res.json());
      } catch (error) {
        $("updated").textContent = "Keine Verbindung";
      }
    }

    function dashboardSignalLevel(rssi) {
      if (rssi >= -55) return 4;
      if (rssi >= -67) return 3;
      if (rssi >= -78) return 2;
      return 1;
    }

    function selectDashboardNetwork(network, button) {
      $("ssidSelect").value = network.ssid || "";
      $("ssidManual").value = network.ssid || "";
      document.querySelectorAll(".wifi-network-option").forEach((option) => option.classList.remove("selected"));
      if (button) button.classList.add("selected");
    }

    function renderDashboardNetworks(networks) {
      const list = $("ssidList");
      list.innerHTML = "";
      const seen = {};
      const unique = (networks || [])
        .sort((a, b) => Number(b.rssi) - Number(a.rssi))
        .filter((network) => {
          const ssid = String(network.ssid || "");
          if (!ssid || seen[ssid]) return false;
          seen[ssid] = true;
          return true;
        });

      if (!unique.length) {
        list.innerHTML = '<div class="wifi-network-empty">Keine sichtbaren Netzwerke gefunden. Die SSID kann unten manuell eingetragen werden.</div>';
        return;
      }

      unique.forEach((network) => {
        const option = document.createElement("button");
        option.type = "button";
        option.className = "wifi-network-option";
        if ($("ssidManual").value === network.ssid) option.classList.add("selected");

        const copy = document.createElement("span");
        const name = document.createElement("span");
        name.className = "wifi-network-name";
        name.textContent = network.ssid;
        const meta = document.createElement("span");
        meta.className = "wifi-network-meta";
        meta.textContent = (network.secure ? "Gesichert" : "Offen") + " \u00b7 " + network.rssi + " dBm";
        copy.appendChild(name);
        copy.appendChild(meta);

        const level = dashboardSignalLevel(Number(network.rssi));
        const signal = document.createElement("span");
        signal.className = "wifi-signal level-" + level;
        signal.setAttribute("aria-label", "Signalstärke " + level + " von 4");
        signal.innerHTML = "<i></i><i></i><i></i><i></i>";

        option.appendChild(copy);
        option.appendChild(signal);
        option.addEventListener("click", () => selectDashboardNetwork(network, option));
        list.appendChild(option);
      });
    }

    async function requestWifiNetworks() {
      let lastError = null;
      let refresh = true;
      for (let poll = 0; poll < 32; poll += 1) {
        const controller = new AbortController();
        const timeout = setTimeout(() => controller.abort(), 4500);
        try {
          const query = refresh ? "?refresh=1" : "";
          const res = await fetch("/api/wifi/scan" + query, {
            cache: "no-store",
            signal: controller.signal
          });
          const data = await res.json();
          if (res.status === 202 || data.scanning) {
            refresh = false;
            await sleep(500);
            continue;
          }
          if (!res.ok) throw new Error(data.message || "WLAN-Suche fehlgeschlagen");
          return data.networks || [];
        } catch (error) {
          lastError = error;
          refresh = true;
          await sleep(600);
        } finally {
          clearTimeout(timeout);
        }
      }
      throw lastError || new Error("WLAN-Suche hat zu lange gedauert");
    }

    async function scanNetworks() {
      $("scanBtn").disabled = true;
      $("ssidList").innerHTML = '<div class="wifi-network-empty">Netzwerke werden gesucht...</div>';
      try {
        renderDashboardNetworks(await requestWifiNetworks());
      } catch (error) {
        $("ssidList").innerHTML = '<div class="wifi-network-empty">WLAN-Suche fehlgeschlagen. Bitte erneut versuchen oder SSID manuell eingeben.</div>';
      } finally {
        $("scanBtn").disabled = false;
      }
    }

    async function waitForWifiConnection(adminPassword) {
      let lastError = null;
      for (let poll = 0; poll < 48; poll += 1) {
        const controller = new AbortController();
        const timeout = setTimeout(() => controller.abort(), 3500);
        try {
          const url = "/api/wifi/connect/status";
          const res = await authFetch(url, { cache: "no-store", signal: controller.signal }, adminPassword);
          const data = await res.json();
          if (!res.ok || !data.ok) {
            const error = new Error(data.message || "Verbindungsstatus nicht verfügbar");
            error.terminal = true;
            throw error;
          }
          if (data.state === "success") return data;
          if (data.state === "failed") {
            const error = new Error(data.message || "WLAN-Verbindung fehlgeschlagen");
            error.terminal = true;
            throw error;
          }
          setNotice(data.state === "scheduled"
            ? "Verbindungstest wird vorbereitet..."
            : "WLAN-Passwort und Verbindung werden geprüft...", "");
          lastError = null;
        } catch (error) {
          if (error && error.terminal) throw error;
          lastError = error;
        } finally {
          clearTimeout(timeout);
        }
        await sleep(700);
      }
      throw lastError || new Error("Der WLAN-Verbindungstest hat zu lange gedauert.");
    }

    async function connectWifi() {
      const ssid = ($("ssidManual").value || $("ssidSelect").value || "").trim();
      const password = $("password").value || "";
      if (!requireAdminInput(setNotice)) return;
      if (!ssid) {
        setNotice("SSID fehlt.", "bad");
        return;
      }

      $("connectBtn").disabled = true;
      setNotice("WLAN-Zugangsdaten werden geprüft...", "");
      try {
        const admin = currentAdminPassword();
        const body = addAdminPassword(new URLSearchParams({ ssid, password }));
        const res = await fetch("/api/wifi/connect", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body,
          cache: "no-store"
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Verbindung fehlgeschlagen");
        await waitForWifiConnection(admin);
        $("password").value = "";
        setNotice("WLAN-Verbindung erfolgreich geprüft und gespeichert.", "good");
        refreshStatus();
      } catch (error) {
        setNotice(error.message || "Verbindung fehlgeschlagen.", "bad");
      } finally {
        $("connectBtn").disabled = false;
      }
    }

    async function forgetWifi() {
      if (!requireAdminInput(setNotice)) return;
      $("forgetBtn").disabled = true;
      setNotice("WLAN wird entfernt...", "");
      try {
        const res = await authFetch("/api/wifi/forget", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Nicht entfernt");
        $("password").value = "";
        setNotice("Gespeicherte Verbindung entfernt.", "good");
        refreshStatus();
      } catch (error) {
        setNotice(error.message || "Zurücksetzen fehlgeschlagen.", "bad");
      } finally {
        $("forgetBtn").disabled = false;
      }
    }

    function collectSettingsParams() {
      const body = new URLSearchParams();
      body.set("mqttHost", $("mqttHost").value.trim());
      body.set("mqttPort", $("mqttPort").value || "1883");
      body.set("mqttUser", $("mqttUser").value.trim());
      body.set("mqttPassword", $("mqttPassword").value || "");
      body.set("mqttPasswordClear", $("mqttPasswordClear").checked ? "1" : "0");
      body.set("mqttTopic", $("mqttTopic").value.trim());
      body.set("intervalSec", $("intervalSec").value || "900");
      body.set("batteryCapacityMah", $("batteryCapacityMah").value || "500");
      body.set("batteryUsablePercent", $("batteryUsablePercent").value || "85");
      body.set("estimatedActiveCurrentMa", $("estimatedActiveCurrentMa").value || "140");
      body.set("estimatedActiveSeconds", $("estimatedActiveSeconds").value || "2");
      body.set("estimatedSleepCurrentMa", $("estimatedSleepCurrentMa").value || "0.26");
      body.set("mqttRetain", $("mqttRetain").checked ? "1" : "0");
      body.set("haDiscovery", $("haDiscovery").checked ? "1" : "0");
      return body;
    }

    async function saveSettings(showNotice = true) {
      if (!requireAdminInput(setSettingsNotice)) throw new Error("Login erforderlich");
      if (showNotice) setSettingsNotice("Einstellungen werden gespeichert...", "");
      const { res, data } = await fetchJsonWithTimeout("/api/settings", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded" },
        body: addAdminPassword(collectSettingsParams())
      }, 9000);
      if (!res.ok || !data.ok) throw new Error(data.message || "Speichern fehlgeschlagen");
      $("mqttPassword").value = "";
      $("mqttPasswordClear").checked = false;
      if (showNotice) setSettingsNotice("Einstellungen gespeichert.", "good");
      await loadSettings();
      return data;
    }

    async function testMqtt() {
      $("mqttTestBtn").disabled = true;
      try {
        await saveSettings(false);
        setSettingsNotice("MQTT-Test läuft...", "");
        const res = await authFetch("/api/mqtt/test", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) {
          const message = data.message || "MQTT Test fehlgeschlagen";
          const detail = data.error_code && !message.includes(data.error_code)
            ? " (" + data.error_code + ")"
            : "";
          throw new Error(message + detail);
        }
        setSettingsNotice("MQTT Test gesendet.", "good");
      } catch (error) {
        setSettingsNotice(error.message || "MQTT Test fehlgeschlagen.", "bad");
      } finally {
        $("mqttTestBtn").disabled = false;
      }
    }

    async function startLowPowerMode() {
      if (lowPowerStartInProgress) return;
      const button = $("powerStartBtn");
      lowPowerStartInProgress = true;
      button.disabled = true;
      button.textContent = "Startet...";
      try {
        await saveSettings(false);
        setSettingsNotice("Batterie-Betrieb startet...", "");
        const { res, data } = await fetchJsonWithTimeout("/api/power/start", { method: "POST" }, 9000);
        if (!res.ok || !data.ok) throw new Error(data.message || "Start fehlgeschlagen");
        setSettingsNotice("Der ESP sendet jetzt einmal und geht dann schlafen.", "good");
        setTimeout(() => {
          lowPowerStartInProgress = false;
          button.disabled = false;
          button.textContent = "Betrieb starten";
          loadSettings();
        }, 4500);
      } catch (error) {
        setSettingsNotice(error.message || "Start fehlgeschlagen.", "bad");
        lowPowerStartInProgress = false;
        button.disabled = false;
        button.textContent = "Betrieb starten";
      }
    }

    async function stopLowPowerMode() {
      if (!requireAdminInput(setSettingsNotice)) return;
      $("powerStopBtn").disabled = true;
      try {
        const res = await authFetch("/api/power/stop", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Stop fehlgeschlagen");
        setSettingsNotice("Batterie-Betrieb deaktiviert.", "good");
        await loadSettings();
      } catch (error) {
        setSettingsNotice(error.message || "Stop fehlgeschlagen.", "bad");
      } finally {
        $("powerStopBtn").disabled = false;
      }
    }

    async function calibrateBattery() {
      const actualVoltage = Number($("batteryActualVoltage").value || 0);
      if (!requireAdminInput(setBatteryCalNotice)) return;
      if (!actualVoltage || actualVoltage < 3.9 || actualVoltage > 4.35) {
        setBatteryCalNotice("Bitte die Spannung des vollständig geladenen Akkus zwischen 3,90 V und 4,35 V eintragen.", "bad");
        return;
      }

      $("batteryCalibrateBtn").disabled = true;
      setBatteryCalNotice("Kalibrierung wird gespeichert...", "");
      try {
        const body = addAdminPassword(new URLSearchParams({ actualVoltage: actualVoltage.toFixed(3) }));
        const res = await fetch("/api/battery/calibrate", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Kalibrierung fehlgeschlagen");
        setBatteryCalNotice("Kalibriert: " + fmt(data.voltage, 2, " V") + " entsprechen " + fmt(data.percent, 1, " %") + " bei Vollpunkt " + fmt(data.fullVoltage, 2, " V") + ".", "good");
        refreshStatus();
      } catch (error) {
        setBatteryCalNotice(error.message || "Kalibrierung fehlgeschlagen.", "bad");
      } finally {
        $("batteryCalibrateBtn").disabled = false;
      }
    }

    async function resetBatteryCalibration() {
      if (!requireAdminInput(setBatteryCalNotice)) return;
      $("batteryCalResetBtn").disabled = true;
      setBatteryCalNotice("Kalibrierung wird zurückgesetzt...", "");
      try {
        const res = await authFetch("/api/battery/calibration/reset", { method: "POST" });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Reset fehlgeschlagen");
        setBatteryCalNotice("Akku-Kalibrierung zurückgesetzt.", "good");
        refreshStatus();
      } catch (error) {
        setBatteryCalNotice(error.message || "Reset fehlgeschlagen.", "bad");
      } finally {
        $("batteryCalResetBtn").disabled = false;
      }
    }

    function uploadFirmware() {
      const file = $("firmwareFile").files[0];
      const token = $("otaPassword").value || currentAdminPassword();

      if (!file) {
        setUpdateNotice("Firmware-Datei fehlt.", "bad");
        return;
      }

      if (!file.name.toLowerCase().endsWith(".bin")) {
        setUpdateNotice("Bitte eine .bin-Firmware-Datei wählen.", "bad");
        return;
      }

      if (!token) {
        setUpdateNotice("Loginpasswort fehlt.", "bad");
        showLogin("Bitte zuerst anmelden oder das Loginpasswort eintragen.", "bad");
        return;
      }

      const form = new FormData();
      form.append("firmware", file, file.name);
      const progress = $("updateProgress");
      const button = $("updateBtn");
      const xhr = new XMLHttpRequest();

      button.disabled = true;
      $("firmwareFile").disabled = true;
      $("otaPassword").disabled = true;
      progress.value = 0;
      setUpdateNotice("Upload startet...", "");

      xhr.upload.onprogress = (event) => {
        if (!event.lengthComputable) return;
        const percent = Math.round((event.loaded / event.total) * 100);
        progress.value = percent;
        setUpdateNotice("Upload " + percent + " %", "");
      };

      xhr.onload = () => {
        let data = {};
        try {
          data = JSON.parse(xhr.responseText || "{}");
        } catch (error) {
          data = {};
        }

        if (xhr.status >= 200 && xhr.status < 300 && data.ok) {
          progress.value = 100;
          setUpdateNotice("Update erfolgreich. Das Gerät startet neu...", "good");
          setTimeout(() => window.location.reload(), 15000);
          return;
        }

        button.disabled = false;
        $("firmwareFile").disabled = false;
        $("otaPassword").disabled = false;
        setUpdateNotice(data.message || "Update fehlgeschlagen.", "bad");
      };

      xhr.onerror = () => {
        button.disabled = false;
        $("firmwareFile").disabled = false;
        $("otaPassword").disabled = false;
        setUpdateNotice("Verbindung während des Updates verloren.", "bad");
      };

      xhr.open("POST", "/api/firmware");
      xhr.setRequestHeader("Authorization", "Bearer " + token);
      xhr.setRequestHeader("X-Firmware-Size", String(file.size));
      xhr.send(form);
    }

    function normalizeFactoryResetConfirm() {
      const field = $("factoryResetConfirm");
      const normalized = field.value.toUpperCase().replace(/\s+/g, "");
      if (field.value !== normalized) field.value = normalized;
      return normalized;
    }

    function updateFactoryResetControls() {
      $("factoryResetBtn").disabled = factoryResetInProgress || normalizeFactoryResetConfirm() !== "RESET";
    }

    async function factoryReset() {
      if (!requireAdminInput(setFactoryResetNotice)) return;
      const confirmText = normalizeFactoryResetConfirm();
      if (confirmText !== "RESET") {
        setFactoryResetNotice("Bitte RESET in das Bestätigungsfeld eintragen.", "bad");
        $("factoryResetConfirm").focus();
        updateFactoryResetControls();
        return;
      }

      factoryResetInProgress = true;
      $("factoryResetBtn").disabled = true;
      $("factoryResetConfirm").disabled = true;
      setFactoryResetNotice("Werkseinstellungen werden wiederhergestellt...", "");
      try {
        const body = addAdminPassword(new URLSearchParams({ confirm: "RESET" }));
        const res = await fetch("/api/factory-reset", {
          method: "POST",
          headers: { "Content-Type": "application/x-www-form-urlencoded" },
          body
        });
        const data = await res.json();
        if (!res.ok || !data.ok) throw new Error(data.message || "Reset fehlgeschlagen");
        storageRemove(localStorage, ADMIN_PASSWORD_KEY);
        storageRemove(sessionStorage, ADMIN_SESSION_KEY);
        setFactoryResetNotice("Zurücksetzen ausgeführt. Das Gerät startet neu und zeigt den Einrichtungsassistenten.", "good");
        setTimeout(() => { window.location.href = "/"; }, 6000);
      } catch (error) {
        factoryResetInProgress = false;
        $("factoryResetConfirm").disabled = false;
        updateFactoryResetControls();
        setFactoryResetNotice(error.message || "Reset fehlgeschlagen.", "bad");
      }
    }

    $("loginForm").addEventListener("submit", handleLoginSubmit);
    $("logoutBtn").addEventListener("click", logout);
    document.querySelectorAll("[data-view-target]").forEach((button) => {
      button.addEventListener("click", () => showDashboardView(button.dataset.viewTarget));
    });
    $("mobileMenuBtn").addEventListener("click", () => document.body.classList.add("menu-open"));
    $("mobileCloseBtn").addEventListener("click", closeMobileMenu);
    $("sidebarBackdrop").addEventListener("click", closeMobileMenu);
    window.addEventListener("hashchange", () => {
      showDashboardView(window.location.hash.slice(1), false);
    });
    $("scanBtn").addEventListener("click", scanNetworks);
    $("ssidManual").addEventListener("input", () => {
      $("ssidSelect").value = "";
      document.querySelectorAll(".wifi-network-option").forEach((option) => option.classList.remove("selected"));
    });
    $("connectBtn").addEventListener("click", connectWifi);
    $("forgetBtn").addEventListener("click", forgetWifi);
    $("mqttTopic").addEventListener("input", updateMqttDerivedTopics);
    $("intervalSec").addEventListener("input", updateEstimatePreview);
    ["batteryCapacityMah", "batteryUsablePercent", "estimatedActiveCurrentMa", "estimatedActiveSeconds", "estimatedSleepCurrentMa"]
      .forEach((id) => $(id).addEventListener("input", updateEstimatePreview));
    $("settingsSaveBtn").addEventListener("click", () => saveSettings(true).catch((error) => setSettingsNotice(error.message, "bad")));
    $("mqttTestBtn").addEventListener("click", testMqtt);
    $("powerStartBtn").addEventListener("click", startLowPowerMode);
    $("powerStopBtn").addEventListener("click", stopLowPowerMode);
    $("batteryCalibrateBtn").addEventListener("click", calibrateBattery);
    $("batteryCalResetBtn").addEventListener("click", resetBatteryCalibration);
    $("updateBtn").addEventListener("click", uploadFirmware);
    $("factoryResetConfirm").addEventListener("input", updateFactoryResetControls);
    $("factoryResetBtn").addEventListener("click", factoryReset);
    $("debugEnabled").addEventListener("change", toggleDebugLog);
    $("debugClearBtn").addEventListener("click", clearDebugLog);
    $("hardwareSensorType").addEventListener("change", () => updateSensorAddressHint(true));
    $("sensorDefaultAddressBtn").addEventListener("click", () => updateSensorAddressHint(true));
    $("i2cScanBtn").addEventListener("click", scanI2cBus);
    $("statusLedEnabled").addEventListener("change", updateStatusLedControls);
    $("statusLedTestBtn").addEventListener("click", testStatusLed);
    $("hardwareSaveBtn").addEventListener("click", saveHardwareSettings);
    window.addEventListener("pageshow", (event) => {
      if (!event.persisted) return;
      lowPowerStartInProgress = false;
      factoryResetInProgress = false;
      $("powerStartBtn").disabled = false;
      $("powerStartBtn").textContent = "Betrieb starten";
      $("factoryResetConfirm").disabled = false;
      updateFactoryResetControls();
      loadSettings();
      refreshStatus();
    });

    updateFactoryResetControls();
    showDashboardView(window.location.hash.slice(1) || "overview", false);
    refreshStatus();
    loadSettings();
    loadHardwareSettings();
    scanNetworks();
    restoreLogin();
    setInterval(refreshStatus, 3000);
  </script>
</body>
</html>
)HTML";

const char SETUP_HTML[] PROGMEM = R"SETUPHTML(
<!doctype html>
<html lang="de">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#11171c">
  <title>Sensor Station Einrichtung</title>
  <style>
    :root {
      color-scheme: light;
      --ink: #15212a;
      --muted: #697680;
      --line: #dce2e5;
      --paper: #f3f5f4;
      --panel: #ffffff;
      --rail: #11171c;
      --rail-soft: #1c252c;
      --teal: #00a895;
      --teal-dark: #007e70;
      --blue: #315ebd;
      --danger: #b64635;
      --shadow: 0 22px 60px rgba(17, 23, 28, 0.11);
    }

    * { box-sizing: border-box; }

    html,
    body { min-height: 100%; }

    body {
      margin: 0;
      background: var(--paper);
      color: var(--ink);
      font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
    }

    button,
    input,
    select { font: inherit; }

    button {
      -webkit-tap-highlight-color: transparent;
      touch-action: manipulation;
    }

    .setup-layout {
      min-height: 100vh;
      display: grid;
      grid-template-columns: 310px minmax(0, 1fr);
    }

    .sidebar {
      position: relative;
      min-height: 100vh;
      padding: 38px 34px 30px;
      background: var(--rail);
      color: #fff;
      display: flex;
      flex-direction: column;
      overflow: hidden;
    }

    .sidebar::after {
      content: "";
      position: absolute;
      right: 0;
      bottom: 0;
      width: 7px;
      height: 38%;
      background: var(--teal);
    }

    .brand {
      display: flex;
      align-items: center;
      gap: 13px;
      min-width: 0;
    }

    .mark {
      width: 42px;
      height: 42px;
      border-radius: 6px;
      background: var(--teal);
      position: relative;
      flex: 0 0 auto;
    }

    .mark::before,
    .mark::after {
      content: "";
      position: absolute;
      border-radius: 50%;
      background: #fff;
    }

    .mark::before {
      width: 15px;
      height: 15px;
      left: 8px;
      bottom: 8px;
      opacity: 0.95;
    }

    .mark::after {
      width: 8px;
      height: 8px;
      right: 8px;
      top: 8px;
      opacity: 0.7;
    }

    .brand strong {
      display: block;
      font-size: 17px;
      line-height: 1.1;
    }

    .brand small {
      display: block;
      margin-top: 4px;
      color: #91a0aa;
      font-size: 12px;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }

    .progress {
      list-style: none;
      margin: 76px 0 36px;
      padding: 0;
      display: grid;
      gap: 3px;
    }

    .progress-item {
      position: relative;
      min-height: 62px;
      display: grid;
      grid-template-columns: 34px minmax(0, 1fr);
      gap: 12px;
      align-items: center;
      color: #788690;
      transition: color 180ms ease;
    }

    .progress-item:not(:last-child)::after {
      content: "";
      position: absolute;
      left: 16px;
      top: 47px;
      width: 1px;
      height: 32px;
      background: #35414a;
    }

    .step-dot {
      width: 34px;
      height: 34px;
      border: 1px solid #47545e;
      border-radius: 50%;
      display: grid;
      place-items: center;
      color: #a0acb4;
      font-size: 12px;
      font-weight: 800;
      background: var(--rail);
      z-index: 1;
    }

    .progress-item b {
      display: block;
      color: inherit;
      font-size: 14px;
    }

    .progress-item span:last-child small {
      display: block;
      margin-top: 3px;
      color: #64727c;
      font-size: 11px;
    }

    .progress-item.active { color: #fff; }

    .progress-item.active .step-dot {
      color: #08110f;
      border-color: var(--teal);
      background: var(--teal);
      box-shadow: 0 0 0 5px rgba(0, 168, 149, 0.12);
    }

    .progress-item.done { color: #afbbc2; }

    .progress-item.done .step-dot {
      color: #fff;
      border-color: var(--teal-dark);
      background: var(--teal-dark);
    }

    .rail-status {
      margin-top: auto;
      padding-top: 22px;
      border-top: 1px solid #303b43;
    }

    .rail-status span {
      display: block;
      color: #6f7d87;
      font-size: 10px;
      font-weight: 800;
      text-transform: uppercase;
    }

    .rail-status b {
      display: block;
      margin-top: 7px;
      color: #c9d1d6;
      font-size: 13px;
      overflow-wrap: anywhere;
    }

    .workspace {
      min-width: 0;
      min-height: 100vh;
      display: flex;
      flex-direction: column;
      background: var(--panel);
    }

    .mobile-header { display: none; }

    .screen {
      display: none;
      width: min(760px, calc(100% - 64px));
      margin: auto;
      padding: 64px 0 34px;
      animation: screen-in 240ms ease both;
    }

    .screen.active { display: block; }

    @keyframes screen-in {
      from { opacity: 0; transform: translateY(8px); }
      to { opacity: 1; transform: translateY(0); }
    }

    .eyebrow {
      margin: 0 0 14px;
      color: var(--teal-dark);
      font-size: 12px;
      font-weight: 850;
      text-transform: uppercase;
    }

    h1,
    h2 {
      margin: 0;
      max-width: 680px;
      line-height: 1.08;
      letter-spacing: 0;
    }

    h1 { font-size: clamp(38px, 6vw, 62px); }
    h2 { font-size: clamp(30px, 4.5vw, 46px); }

    .lead {
      max-width: 620px;
      margin: 18px 0 0;
      color: var(--muted);
      font-size: 17px;
      line-height: 1.62;
    }

    .welcome-visual {
      height: 206px;
      margin: 44px 0 18px;
      border: 1px solid var(--line);
      border-radius: 8px;
      background: #eef2f1;
      position: relative;
      overflow: hidden;
    }

    .device {
      position: absolute;
      width: min(330px, 70%);
      height: 126px;
      right: 9%;
      bottom: -2px;
      border: 1px solid #cfd7da;
      border-bottom: 0;
      border-radius: 8px 8px 0 0;
      background: #fff;
      box-shadow: var(--shadow);
      padding: 24px;
    }

    .device::before {
      content: "";
      position: absolute;
      width: 11px;
      height: 11px;
      top: 15px;
      right: 16px;
      border-radius: 50%;
      background: var(--teal);
      box-shadow: 0 0 0 5px rgba(0, 168, 149, 0.12);
    }

    .reading {
      font-size: 40px;
      font-weight: 800;
      line-height: 1;
    }

    .reading small {
      font-size: 15px;
      color: var(--muted);
    }

    .reading-label {
      margin-top: 9px;
      color: var(--muted);
      font-size: 12px;
    }

    .sensor-symbol {
      position: absolute;
      width: 112px;
      height: 112px;
      left: 10%;
      top: 28px;
      border-radius: 50%;
      border: 22px solid var(--rail-soft);
      box-shadow: inset 0 0 0 8px var(--teal);
    }

    .form-stack {
      display: grid;
      gap: 20px;
      margin-top: 36px;
    }

    .form-grid {
      display: grid;
      grid-template-columns: repeat(2, minmax(0, 1fr));
      gap: 18px;
    }

    .field {
      min-width: 0;
      display: grid;
      gap: 8px;
    }

    .field.full { grid-column: 1 / -1; }

    label {
      color: #34434d;
      font-size: 13px;
      font-weight: 800;
    }

    input,
    select {
      width: 100%;
      height: 50px;
      border: 1px solid #cbd4d8;
      border-radius: 5px;
      background: #fff;
      color: var(--ink);
      padding: 0 14px;
      outline: none;
      transition: border-color 140ms ease, box-shadow 140ms ease;
    }

    input:focus,
    select:focus {
      border-color: var(--teal-dark);
      box-shadow: 0 0 0 3px rgba(0, 168, 149, 0.13);
    }

    input::placeholder { color: #98a3aa; }

    .help {
      color: var(--muted);
      font-size: 12px;
      line-height: 1.45;
    }

    .address-preview {
      min-height: 64px;
      padding: 13px 16px;
      border-left: 4px solid var(--teal);
      background: #f0f5f3;
    }

    .address-preview span {
      display: block;
      color: var(--muted);
      font-size: 11px;
      font-weight: 800;
      text-transform: uppercase;
    }

    .address-preview b {
      display: block;
      margin-top: 6px;
      font-size: 16px;
      overflow-wrap: anywhere;
    }

    .section-tools {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 16px;
      margin: 30px 0 12px;
    }

    .section-tools b { font-size: 14px; }

    .text-button {
      min-height: 38px;
      border: 0;
      padding: 0 4px;
      color: var(--teal-dark);
      background: transparent;
      cursor: pointer;
      font-weight: 800;
    }

    .text-button:disabled {
      color: var(--muted);
      cursor: not-allowed;
    }

    .network-list {
      min-height: 166px;
      max-height: 274px;
      border: 1px solid var(--line);
      border-radius: 6px;
      background: #fff;
      overflow-y: auto;
    }

    .network-empty {
      min-height: 164px;
      display: grid;
      place-items: center;
      padding: 24px;
      color: var(--muted);
      text-align: center;
    }

    .network-option {
      width: 100%;
      min-height: 64px;
      display: grid;
      grid-template-columns: minmax(0, 1fr) auto;
      align-items: center;
      gap: 16px;
      padding: 12px 15px;
      border: 0;
      border-bottom: 1px solid #edf0f2;
      background: #fff;
      color: var(--ink);
      text-align: left;
      cursor: pointer;
    }

    .network-option:last-child { border-bottom: 0; }
    .network-option:hover { background: #f7f9f8; }

    .network-option.selected {
      background: #eaf5f2;
      box-shadow: inset 4px 0 0 var(--teal);
    }

    .network-name {
      display: block;
      font-weight: 800;
      overflow: hidden;
      text-overflow: ellipsis;
      white-space: nowrap;
    }

    .network-meta {
      display: block;
      margin-top: 4px;
      color: var(--muted);
      font-size: 11px;
    }

    .signal {
      display: flex;
      align-items: flex-end;
      gap: 2px;
      width: 27px;
      height: 20px;
    }

    .signal i {
      display: block;
      width: 4px;
      background: #d3dade;
      border-radius: 1px 1px 0 0;
    }

    .signal i:nth-child(1) { height: 5px; }
    .signal i:nth-child(2) { height: 9px; }
    .signal i:nth-child(3) { height: 14px; }
    .signal i:nth-child(4) { height: 19px; }
    .signal.level-1 i:nth-child(-n+1),
    .signal.level-2 i:nth-child(-n+2),
    .signal.level-3 i:nth-child(-n+3),
    .signal.level-4 i:nth-child(-n+4) { background: var(--teal-dark); }

    .manual-network {
      margin-top: 14px;
      padding: 16px;
      background: #f5f7f7;
      border-radius: 6px;
    }

    .security-note {
      display: grid;
      grid-template-columns: 42px minmax(0, 1fr);
      gap: 15px;
      align-items: start;
      margin-top: 28px;
      padding: 18px;
      border: 1px solid var(--line);
      border-radius: 6px;
      background: #fafbfb;
    }

    .lock {
      width: 38px;
      height: 34px;
      margin-top: 8px;
      border-radius: 4px;
      background: var(--rail-soft);
      position: relative;
    }

    .lock::before {
      content: "";
      position: absolute;
      width: 20px;
      height: 18px;
      left: 7px;
      top: -13px;
      border: 4px solid var(--rail-soft);
      border-bottom: 0;
      border-radius: 13px 13px 0 0;
    }

    .security-note b { display: block; }

    .security-note p {
      margin: 6px 0 0;
      color: var(--muted);
      font-size: 13px;
      line-height: 1.5;
    }

    .review {
      margin-top: 34px;
      border-top: 1px solid var(--line);
    }

    .review-row {
      min-height: 70px;
      display: grid;
      grid-template-columns: 180px minmax(0, 1fr) auto;
      align-items: center;
      gap: 18px;
      border-bottom: 1px solid var(--line);
    }

    .review-row span {
      color: var(--muted);
      font-size: 13px;
    }

    .review-row b {
      min-width: 0;
      overflow-wrap: anywhere;
    }

    .edit-button {
      min-height: 36px;
      border: 0;
      color: var(--teal-dark);
      background: transparent;
      font-weight: 800;
      cursor: pointer;
    }

    .actions {
      display: flex;
      align-items: center;
      justify-content: flex-end;
      gap: 10px;
      margin-top: 38px;
    }

    .actions .spacer { flex: 1; }

    .button {
      min-width: 138px;
      min-height: 48px;
      border: 1px solid transparent;
      border-radius: 5px;
      padding: 0 18px;
      cursor: pointer;
      font-weight: 800;
      transition: background 140ms ease, border-color 140ms ease, opacity 140ms ease;
    }

    .button.primary {
      color: #fff;
      background: var(--teal-dark);
    }

    .button.primary:hover { background: #006d61; }

    .button.secondary {
      color: #31404a;
      border-color: #cfd7db;
      background: #fff;
    }

    .button.secondary:hover { background: #f4f6f6; }

    .button:disabled {
      cursor: not-allowed;
      opacity: 0.58;
    }

    .notice {
      min-height: 22px;
      margin-top: 13px;
      color: var(--muted);
      font-size: 13px;
      line-height: 1.45;
    }

    .notice.good { color: var(--teal-dark); font-weight: 800; }
    .notice.bad { color: var(--danger); font-weight: 800; }

    .success-mark {
      width: 74px;
      height: 74px;
      margin-bottom: 30px;
      border-radius: 50%;
      display: grid;
      place-items: center;
      color: #fff;
      background: var(--teal-dark);
      font-size: 38px;
      font-weight: 500;
    }

    .success-address {
      display: block;
      width: 100%;
      margin-top: 30px;
      padding: 18px;
      border: 1px solid var(--line);
      border-radius: 6px;
      color: var(--teal-dark);
      background: #f0f5f3;
      font-size: 18px;
      font-weight: 800;
      overflow-wrap: anywhere;
    }

    @media (max-width: 860px) {
      .setup-layout { grid-template-columns: 230px minmax(0, 1fr); }
      .sidebar { padding: 28px 23px 24px; }
      .progress { margin-top: 54px; }
      .progress-item span:last-child small { display: none; }
      .screen { width: min(700px, calc(100% - 44px)); }
    }

    @media (max-width: 680px) {
      .setup-layout { display: block; }

      .sidebar {
        min-height: 0;
        height: auto;
        padding: 18px 18px 15px;
      }

      .sidebar::after {
        width: 34%;
        height: 4px;
      }

      .brand .brand-copy small,
      .rail-status,
      .progress-item span:last-child { display: none; }

      .brand strong { font-size: 15px; }

      .mark {
        width: 34px;
        height: 34px;
      }

      .progress {
        position: absolute;
        top: 20px;
        right: 18px;
        margin: 0;
        display: flex;
        gap: 6px;
      }

      .progress-item {
        min-height: 0;
        display: block;
      }

      .progress-item:not(:last-child)::after { display: none; }

      .step-dot {
        width: 25px;
        height: 25px;
        font-size: 10px;
      }

      .progress-item.active .step-dot { box-shadow: none; }

      .workspace { min-height: calc(100vh - 67px); }

      .mobile-header {
        display: block;
        padding: 14px 20px;
        border-bottom: 1px solid var(--line);
        color: var(--muted);
        font-size: 12px;
        font-weight: 800;
      }

      .screen {
        width: calc(100% - 36px);
        padding: 38px 0 28px;
      }

      h1 { font-size: 38px; }
      h2 { font-size: 31px; }
      .lead { font-size: 15px; }
      .welcome-visual { height: 175px; margin-top: 32px; }
      .sensor-symbol { width: 78px; height: 78px; border-width: 16px; left: 7%; }
      .device { right: 5%; width: 72%; }
      .form-grid { grid-template-columns: 1fr; }
      .field.full { grid-column: auto; }
      .review-row { grid-template-columns: 1fr auto; gap: 4px 12px; padding: 14px 0; }
      .review-row span { grid-column: 1 / -1; }
      .actions { flex-wrap: wrap; }
      .actions .spacer { display: none; }
      .button { flex: 1 1 130px; }
      .button.primary { order: -1; flex-basis: 100%; }
    }
  </style>
</head>
<body>
  <div class="setup-layout">
    <aside class="sidebar">
      <div class="brand">
        <span class="mark" aria-hidden="true"></span>
        <div class="brand-copy">
          <strong>Sensor Station</strong>
          <small id="chipLine">ESP32 Feather</small>
        </div>
      </div>

      <ol class="progress" aria-label="Fortschritt">
        <li class="progress-item active" data-progress="0">
          <span class="step-dot">1</span>
          <span><b>Willkommen</b><small>Einrichtung starten</small></span>
        </li>
        <li class="progress-item" data-progress="1">
          <span class="step-dot">2</span>
          <span><b>Gerät &amp; Sensor</b><small>Name und Hardware</small></span>
        </li>
        <li class="progress-item" data-progress="2">
          <span class="step-dot">3</span>
          <span><b>Netzwerk</b><small>Mit WLAN verbinden</small></span>
        </li>
        <li class="progress-item" data-progress="3">
          <span class="step-dot">4</span>
          <span><b>Sicherheit</b><small>Zugriff schützen</small></span>
        </li>
        <li class="progress-item" data-progress="4">
          <span class="step-dot">5</span>
          <span><b>Abschluss</b><small>Angaben prüfen</small></span>
        </li>
      </ol>

      <div class="rail-status">
        <span>Verbunden mit</span>
        <b id="apName">SHT45 Setup-Netzwerk</b>
      </div>
    </aside>

    <main class="workspace">
      <div class="mobile-header" id="mobileStep">Schritt 1 von 5</div>

      <section class="screen active" data-screen="0">
        <p class="eyebrow">Ersteinrichtung</p>
        <h1>Willkommen bei deiner Sensor Station.</h1>
        <p class="lead">In wenigen Schritten bekommt der Sensor einen eindeutigen Namen, Zugang zu deinem WLAN und ein eigenes Loginpasswort.</p>

        <div class="welcome-visual" aria-hidden="true">
          <span class="sensor-symbol"></span>
          <div class="device">
            <div class="reading">22,4 <small>&deg;C</small></div>
            <div class="reading-label">Temperatur und Luftfeuchte im Blick</div>
          </div>
        </div>

        <div class="actions">
          <span class="spacer"></span>
          <button class="button primary" type="button" data-next>Los geht's</button>
        </div>
      </section>

      <section class="screen" data-screen="1">
        <p class="eyebrow">Gerät &amp; Sensor</p>
        <h2>Gib der Station einen Namen und wähle den Sensor.</h2>
        <p class="lead">Der Anzeigename erscheint später im Dashboard. Sensorprofil und I²C-Adresse bestimmen, welche Messwerte erfasst werden.</p>

        <div class="form-stack">
          <div class="form-grid">
            <div class="field">
              <label for="deviceName">Gerätename</label>
              <input id="deviceName" maxlength="40" autocomplete="off" placeholder="SHT45 Wohnzimmer">
              <span class="help">Zum Beispiel Raum oder Einsatzzweck.</span>
            </div>
            <div class="field">
              <label for="localName">Lokaler Netzwerkname</label>
              <input id="localName" maxlength="31" autocomplete="off" autocapitalize="none" placeholder="sht45-wohnzimmer">
              <span class="help">Nur Buchstaben, Zahlen und Bindestriche.</span>
            </div>
            <div class="field">
              <label for="setupSensorType">Sensortyp</label>
              <select id="setupSensorType">
                <option value="sht45">Sensirion SHT45</option>
                <option value="lm75">LM75 Temperatursensor</option>
              </select>
              <span class="help">Der LM75 liefert ausschließlich Temperaturwerte.</span>
            </div>
            <div class="field">
              <label for="setupSensorAddress">I²C-Adresse</label>
              <input id="setupSensorAddress" maxlength="4" autocomplete="off" autocapitalize="none" placeholder="0x44">
              <span class="help" id="setupSensorHint">Der SHT45 verwendet fest 0x44.</span>
            </div>
          </div>
          <div class="address-preview">
            <span>Deine künftige Adresse</span>
            <b id="addressPreview">http://sht45.local</b>
          </div>
        </div>

        <div class="notice" id="identityMessage" aria-live="polite"></div>
        <div class="actions">
          <button class="button secondary" type="button" data-back>Zurück</button>
          <span class="spacer"></span>
          <button class="button primary" type="button" data-next>Weiter</button>
        </div>
      </section>

      <section class="screen" data-screen="2">
        <p class="eyebrow">Netzwerk</p>
        <h2>Wähle dein WLAN aus.</h2>
        <p class="lead">Die Station nutzt dieses Netzwerk später für Dashboard, MQTT und OTA-Updates.</p>

        <div class="section-tools">
          <b>Verfügbare Netzwerke</b>
          <button class="text-button" id="scanBtn" type="button">Neu suchen</button>
        </div>
        <div class="network-list" id="networkList">
          <div class="network-empty">Netzwerke werden gesucht...</div>
        </div>

        <div class="manual-network">
          <div class="form-grid">
            <div class="field">
              <label for="ssidManual">WLAN-Name (SSID)</label>
              <input id="ssidManual" maxlength="32" autocomplete="off" placeholder="Netzwerk auswählen oder eingeben">
            </div>
            <div class="field">
              <label for="wifiPassword">WLAN-Passwort</label>
              <input id="wifiPassword" maxlength="64" type="password" autocomplete="current-password" placeholder="Passwort des WLANs">
            </div>
          </div>
        </div>

        <div class="notice" id="networkMessage" aria-live="polite"></div>
        <div class="actions">
          <button class="button secondary" type="button" data-back>Zurück</button>
          <span class="spacer"></span>
          <button class="button primary" type="button" data-next>Weiter</button>
        </div>
      </section>

      <section class="screen" data-screen="3">
        <p class="eyebrow">Sicherheit</p>
        <h2>Lege dein Loginpasswort fest.</h2>
        <p class="lead">Mit diesem Passwort meldest du dich später an der Weboberfläche an und kannst Einstellungen, MQTT, Energiesparmodus oder Firmware ändern.</p>

        <div class="form-stack">
          <div class="form-grid">
            <div class="field">
              <label for="newAdminPassword">Loginpasswort</label>
              <input id="newAdminPassword" minlength="6" maxlength="64" type="password" autocomplete="new-password" placeholder="Mindestens 6 Zeichen">
            </div>
            <div class="field">
              <label for="confirmAdminPassword">Passwort wiederholen</label>
              <input id="confirmAdminPassword" minlength="6" maxlength="64" type="password" autocomplete="new-password" placeholder="Erneut eingeben">
            </div>
          </div>
        </div>

        <div class="security-note">
          <span class="lock" aria-hidden="true"></span>
          <div>
            <b>Bitte gut aufbewahren</b>
            <p>Das Loginpasswort ist unabhängig von deinem WLAN-Passwort. Es wird nur lokal auf dieser Station gespeichert.</p>
          </div>
        </div>

        <div class="notice" id="securityMessage" aria-live="polite"></div>
        <div class="actions">
          <button class="button secondary" type="button" data-back>Zurück</button>
          <span class="spacer"></span>
          <button class="button primary" type="button" data-next>Weiter</button>
        </div>
      </section>

      <section class="screen" data-screen="4">
        <p class="eyebrow">Fast geschafft</p>
        <h2>Prüfe deine Angaben.</h2>
        <p class="lead">Nach dem Abschluss verbindet sich die Station mit deinem WLAN und ist unter der neuen Adresse erreichbar.</p>

        <div class="review">
          <div class="review-row">
            <span>Gerätename</span>
            <b id="reviewDevice">--</b>
            <button class="edit-button" type="button" data-edit="1">Ändern</button>
          </div>
          <div class="review-row">
            <span>Lokale Adresse</span>
            <b id="reviewAddress">--</b>
            <button class="edit-button" type="button" data-edit="1">Ändern</button>
          </div>
          <div class="review-row">
            <span>Sensor</span>
            <b id="reviewSensor">--</b>
            <button class="edit-button" type="button" data-edit="1">Ändern</button>
          </div>
          <div class="review-row">
            <span>WLAN</span>
            <b id="reviewWifi">--</b>
            <button class="edit-button" type="button" data-edit="2">Ändern</button>
          </div>
          <div class="review-row">
            <span>Login</span>
            <b>Loginpasswort eingerichtet</b>
            <button class="edit-button" type="button" data-edit="3">Ändern</button>
          </div>
        </div>

        <div class="notice" id="setupMessage" aria-live="polite"></div>
        <div class="actions">
          <button class="button secondary" type="button" data-back>Zurück</button>
          <span class="spacer"></span>
          <button class="button primary" id="finishBtn" type="button">Einrichtung abschließen</button>
        </div>
      </section>

      <section class="screen" data-screen="5">
        <div class="success-mark" aria-hidden="true">&#10003;</div>
        <p class="eyebrow">Einrichtung abgeschlossen</p>
        <h2>Deine Station ist startklar.</h2>
        <p class="lead">Sie verbindet sich jetzt mit dem ausgewählten WLAN. Wechsel bei Bedarf zurück in dein Heimnetz und öffne danach das Dashboard.</p>
        <span class="success-address" id="successAddress">http://sht45.local</span>
        <div class="notice good" id="successMessage">Die Verbindung kann einen kurzen Moment dauern.</div>
        <div class="actions">
          <span class="spacer"></span>
          <button class="button primary" id="openDashboardBtn" type="button">Dashboard öffnen</button>
        </div>
      </section>
    </main>
  </div>

  <script>
    const $ = (id) => document.getElementById(id);
    const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
    const ADMIN_PASSWORD_KEY = "sht45AdminPassword";
    const screens = Array.from(document.querySelectorAll("[data-screen]"));
    const progressItems = Array.from(document.querySelectorAll("[data-progress]"));
    let currentStep = 0;
    let selectedNetwork = null;
    let setupSubmitting = false;
    let scanRequestId = 0;
    let scanController = null;
    let scanStarted = false;

    function setNotice(id, text, tone) {
      const el = $(id);
      el.textContent = text || "";
      el.className = "notice" + (tone ? " " + tone : "");
    }

    function showStep(step) {
      const previousStep = currentStep;
      currentStep = Math.max(0, Math.min(5, Number(step) || 0));
      if (previousStep === 2 && currentStep !== 2) {
        cancelSetupScanPolling();
        scanStarted = false;
      }
      screens.forEach((screen) => {
        screen.classList.toggle("active", Number(screen.dataset.screen) === currentStep);
      });
      progressItems.forEach((item) => {
        const index = Number(item.dataset.progress);
        item.classList.toggle("active", index === currentStep);
        item.classList.toggle("done", currentStep > index);
        const dot = item.querySelector(".step-dot");
        dot.textContent = currentStep > index ? "\u2713" : String(index + 1);
      });
      $("mobileStep").textContent = currentStep < 5 ? "Schritt " + (currentStep + 1) + " von 5" : "Einrichtung abgeschlossen";
      if (currentStep === 4) updateReview();
      if (currentStep === 2 && !scanStarted) {
        scanStarted = true;
        scanNetworks();
      }
      window.scrollTo(0, 0);
    }

    function normalizeLocalName(value, trimEdges = true) {
      let out = String(value || "").toLowerCase().trim().replace(/[^a-z0-9 _-]+/g, "-");
      out = out.replace(/[ _-]+/g, "-");
      out = trimEdges ? out.replace(/^-+|-+$/g, "") : out.replace(/^-+/g, "");
      out = out.slice(0, 31);
      return trimEdges ? out.replace(/-+$/g, "") : out;
    }

    function setupDefaultSensorAddress(type) {
      return type === "lm75" ? "0x48" : "0x44";
    }

    function updateSetupSensorHint(resetAddress = false) {
      const type = $("setupSensorType").value;
      if (resetAddress) $("setupSensorAddress").value = setupDefaultSensorAddress(type);
      $("setupSensorHint").textContent = type === "lm75"
        ? "Standard ist 0x48; über A0 bis A2 sind 0x48 bis 0x4F möglich."
        : "Der SHT45 verwendet fest die Adresse 0x44.";
    }

    function i2cAddressIsValid(value) {
      const text = String(value || "").trim();
      const parsed = /^0x/i.test(text) ? Number.parseInt(text.slice(2), 16) : Number.parseInt(text, 10);
      return Number.isInteger(parsed) && parsed >= 0x08 && parsed <= 0x77;
    }

    function currentUrl() {
      return "http://" + (normalizeLocalName($("localName").value) || "sht45") + ".local";
    }

    function updateAddressPreview() {
      const draft = normalizeLocalName($("localName").value, false);
      if ($("localName").value !== draft) $("localName").value = draft;
      $("addressPreview").textContent = currentUrl();
    }

    function commitLocalNameInput() {
      const normalized = normalizeLocalName($("localName").value);
      if ($("localName").value !== normalized) $("localName").value = normalized;
      updateAddressPreview();
    }

    function validateStep(step) {
      if (step === 1) {
        const deviceName = $("deviceName").value.trim();
        const localName = normalizeLocalName($("localName").value);
        if (!deviceName) {
          setNotice("identityMessage", "Bitte gib dem Gerät einen Namen.", "bad");
          return false;
        }
        if (localName.length < 2) {
          setNotice("identityMessage", "Der lokale Netzwerkname ist zu kurz.", "bad");
          return false;
        }
        if (!i2cAddressIsValid($("setupSensorAddress").value)) {
          setNotice("identityMessage", "Die I²C-Adresse muss zwischen 0x08 und 0x77 liegen.", "bad");
          return false;
        }
        setNotice("identityMessage", "", "");
      }

      if (step === 2) {
        if (!$("ssidManual").value.trim()) {
          setNotice("networkMessage", "Bitte wähle ein WLAN oder gib die SSID ein.", "bad");
          return false;
        }
        setNotice("networkMessage", "", "");
      }

      if (step === 3) {
        const admin = $("newAdminPassword").value || "";
        const confirm = $("confirmAdminPassword").value || "";
        if (admin.length < 6) {
          setNotice("securityMessage", "Das Loginpasswort muss mindestens 6 Zeichen haben.", "bad");
          return false;
        }
        if (admin !== confirm) {
          setNotice("securityMessage", "Die beiden Passwörter stimmen nicht überein.", "bad");
          return false;
        }
        setNotice("securityMessage", "", "");
      }

      return true;
    }

    function goNext() {
      if (!validateStep(currentStep)) return;
      showStep(currentStep + 1);
    }

    function signalLevel(rssi) {
      if (rssi >= -55) return 4;
      if (rssi >= -67) return 3;
      if (rssi >= -78) return 2;
      return 1;
    }

    function selectNetwork(network, button) {
      selectedNetwork = network;
      $("ssidManual").value = network.ssid || "";
      document.querySelectorAll(".network-option").forEach((option) => option.classList.remove("selected"));
      if (button) button.classList.add("selected");
      setNotice("networkMessage", network.secure ? "Netzwerk ausgewählt. Bitte WLAN-Passwort eingeben." : "Offenes Netzwerk ausgewählt.", "");
      $("wifiPassword").focus();
    }

    function renderNetworks(networks) {
      const list = $("networkList");
      list.innerHTML = "";
      const unique = [];
      const seen = {};
      (networks || []).sort((a, b) => Number(b.rssi) - Number(a.rssi)).forEach((network) => {
        const ssid = String(network.ssid || "");
        if (!ssid || seen[ssid]) return;
        seen[ssid] = true;
        unique.push(network);
      });

      if (!unique.length) {
        list.innerHTML = '<div class="network-empty">Keine sichtbaren Netzwerke gefunden. Du kannst die SSID unten manuell eingeben.</div>';
        return;
      }

      unique.forEach((network) => {
        const option = document.createElement("button");
        option.type = "button";
        option.className = "network-option";
        if ($("ssidManual").value === network.ssid) option.classList.add("selected");

        const copy = document.createElement("span");
        const name = document.createElement("span");
        name.className = "network-name";
        name.textContent = network.ssid;
        const meta = document.createElement("span");
        meta.className = "network-meta";
        meta.textContent = (network.secure ? "Gesichert" : "Offen") + " \u00b7 " + network.rssi + " dBm";
        copy.appendChild(name);
        copy.appendChild(meta);

        const signal = document.createElement("span");
        signal.className = "signal level-" + signalLevel(Number(network.rssi));
        signal.setAttribute("aria-label", "Signalstärke " + signalLevel(Number(network.rssi)) + " von 4");
        signal.innerHTML = "<i></i><i></i><i></i><i></i>";

        option.appendChild(copy);
        option.appendChild(signal);
        option.addEventListener("click", () => selectNetwork(network, option));
        list.appendChild(option);
      });
    }

    async function loadSetupStatus() {
      try {
        const res = await fetch("/api/setup/status", { cache: "no-store" });
        const data = await res.json();
        $("deviceName").value = data.deviceName || "SHT45 Station";
        $("localName").value = data.localName || "sht45";
        $("setupSensorType").value = data.sensorType || "sht45";
        $("setupSensorAddress").value = data.sensorAddressHex || setupDefaultSensorAddress(data.sensorType);
        $("chipLine").textContent = data.chipId ? "ESP32 " + data.chipId : "ESP32 Feather";
        $("apName").textContent = data.apSsid || "SHT45 Setup-Netzwerk";
        updateSetupSensorHint(false);
        updateAddressPreview();
      } catch (error) {
        setNotice("identityMessage", "Gerätedaten konnten nicht geladen werden.", "bad");
      }
    }

    function cancelSetupScanPolling() {
      scanRequestId += 1;
      if (scanController) {
        scanController.abort();
        scanController = null;
      }
    }

    async function requestWifiNetworks(requestId) {
      let lastError = null;
      let refresh = true;
      for (let poll = 0; poll < 32; poll += 1) {
        if (requestId !== scanRequestId) throw new Error("scan-cancelled");
        const controller = new AbortController();
        scanController = controller;
        const timeout = setTimeout(() => controller.abort(), 4500);
        try {
          const query = refresh ? "?refresh=1" : "";
          const res = await fetch("/api/wifi/scan" + query, {
            cache: "no-store",
            signal: controller.signal
          });
          const data = await res.json();
          if (requestId !== scanRequestId) throw new Error("scan-cancelled");
          if (res.status === 202 || data.scanning) {
            refresh = false;
            await sleep(500);
            continue;
          }
          if (!res.ok) throw new Error(data.message || "WLAN-Suche fehlgeschlagen");
          return data.networks || [];
        } catch (error) {
          if (requestId !== scanRequestId) throw new Error("scan-cancelled");
          lastError = error;
          refresh = true;
          await sleep(600);
        } finally {
          clearTimeout(timeout);
          if (scanController === controller) scanController = null;
        }
      }
      throw lastError || new Error("WLAN-Suche hat zu lange gedauert");
    }

    async function scanNetworks() {
      cancelSetupScanPolling();
      const requestId = scanRequestId;
      $("scanBtn").disabled = true;
      $("scanBtn").textContent = "Suche...";
      $("networkList").innerHTML = '<div class="network-empty">Netzwerke werden gesucht...</div>';
      try {
        renderNetworks(await requestWifiNetworks(requestId));
      } catch (error) {
        if (requestId === scanRequestId) {
          $("networkList").innerHTML = '<div class="network-empty">WLAN-Suche fehlgeschlagen. Bitte erneut versuchen oder SSID manuell eingeben.</div>';
        }
      } finally {
        if (requestId === scanRequestId) {
          $("scanBtn").disabled = false;
          $("scanBtn").textContent = "Neu suchen";
        }
      }
    }

    function updateReview() {
      $("reviewDevice").textContent = $("deviceName").value.trim() || "SHT45 Station";
      $("reviewAddress").textContent = currentUrl();
      $("reviewSensor").textContent = ($("setupSensorType").value === "lm75" ? "LM75" : "SHT45") + " · " + $("setupSensorAddress").value.trim();
      $("reviewWifi").textContent = $("ssidManual").value.trim() || "--";
    }

    async function waitForSetupWifiTest(admin) {
      let lastError = null;
      for (let poll = 0; poll < 52; poll += 1) {
        const controller = new AbortController();
        const timeout = setTimeout(() => controller.abort(), 3500);
        try {
          const url = "/api/wifi/connect/status";
          const headers = admin ? { Authorization: "Bearer " + admin } : {};
          const res = await fetch(url, { cache: "no-store", signal: controller.signal, headers });
          const data = await res.json();
          if (!res.ok || !data.ok) {
            const error = new Error(data.message || "Verbindungsstatus nicht verfügbar");
            error.terminal = true;
            throw error;
          }
          if (data.state === "success") return data;
          if (data.state === "failed") {
            const error = new Error(data.message || "WLAN-Verbindung fehlgeschlagen");
            error.terminal = true;
            throw error;
          }
          setNotice(
            "setupMessage",
            data.state === "scheduled"
              ? "Die Zugangsdaten liegen für den Test bereit. Verbindungstest startet gleich..."
              : "WLAN-Passwort und Verbindung werden geprüft...",
            ""
          );
          lastError = null;
        } catch (error) {
          if (error && error.terminal) throw error;
          lastError = error;
        } finally {
          clearTimeout(timeout);
        }
        await sleep(700);
      }
      throw lastError || new Error("Der WLAN-Verbindungstest hat zu lange gedauert.");
    }

    async function finishSetup() {
      if (setupSubmitting) return;
      if (!validateStep(1) || !validateStep(2) || !validateStep(3)) return;

      const finishButton = $("finishBtn");
      const admin = $("newAdminPassword").value || "";
      const localName = normalizeLocalName($("localName").value);
      $("localName").value = localName;
      updateAddressPreview();
      setupSubmitting = true;
      cancelSetupScanPolling();
      finishButton.disabled = true;
      finishButton.textContent = "WLAN wird geprüft...";
      setNotice("setupMessage", "Einstellungen werden übertragen. Danach wird die WLAN-Verbindung geprüft.", "");

      try {
        const body = new URLSearchParams({
          deviceName: $("deviceName").value.trim() || "SHT45 Station",
          localName,
          sensorType: $("setupSensorType").value,
          sensorAddress: $("setupSensorAddress").value.trim(),
          ssid: $("ssidManual").value.trim(),
          password: $("wifiPassword").value || "",
          newAdminPassword: admin,
          adminPassword: admin
        });
        let data = null;
        let lastError = null;
        for (let attempt = 0; attempt < 2; attempt += 1) {
          const controller = new AbortController();
          const timeout = setTimeout(() => controller.abort(), 4500);
          try {
            const res = await fetch("/api/setup/complete", {
              method: "POST",
              headers: { "Content-Type": "application/x-www-form-urlencoded" },
              body: body.toString(),
              cache: "no-store",
              signal: controller.signal
            });
            const text = await res.text();
            try {
              data = JSON.parse(text);
            } catch (_) {
              throw new Error("Ungültige Antwort der Station.");
            }
            if (!res.ok || !data.ok) throw new Error(data.message || "Setup fehlgeschlagen");
            lastError = null;
            break;
          } catch (error) {
            lastError = error;
            if (attempt === 0) await sleep(500);
          } finally {
            clearTimeout(timeout);
          }
        }
        if (lastError || !data) throw lastError || new Error("Setup fehlgeschlagen");
        data = await waitForSetupWifiTest(admin);
        try {
          localStorage.setItem(ADMIN_PASSWORD_KEY, admin);
        } catch (_) {
          // Private Browsermodi dürfen lokalen Speicher blockieren; das Setup ist trotzdem gültig.
        }
        const target = data.mdnsUrl || currentUrl();
        $("successAddress").textContent = target;
        $("openDashboardBtn").dataset.url = target;
        showStep(5);
      } catch (error) {
        try {
          await sleep(800);
          const statusResponse = await fetch("/api/setup/status", { cache: "no-store" });
          const status = await statusResponse.json();
          if (statusResponse.ok && status.complete) {
            try {
              localStorage.setItem(ADMIN_PASSWORD_KEY, admin);
            } catch (_) {
              // Der Benutzer kann das Loginpasswort später erneut eingeben.
            }
            const target = status.mdnsUrl || currentUrl();
            $("successAddress").textContent = target;
            $("openDashboardBtn").dataset.url = target;
            showStep(5);
            return;
          }
        } catch (_) {
          // The original error below is more useful when the station is unreachable.
        }
        setNotice("setupMessage", error.message || "Setup fehlgeschlagen.", "bad");
        setupSubmitting = false;
        finishButton.disabled = false;
        finishButton.textContent = "Einrichtung abschließen";
      }
    }

    document.querySelectorAll("[data-next]").forEach((button) => button.addEventListener("click", goNext));
    document.querySelectorAll("[data-back]").forEach((button) => button.addEventListener("click", () => showStep(currentStep - 1)));
    document.querySelectorAll("[data-edit]").forEach((button) => button.addEventListener("click", () => showStep(Number(button.dataset.edit))));
    $("localName").addEventListener("input", updateAddressPreview);
    $("localName").addEventListener("blur", commitLocalNameInput);
    $("setupSensorType").addEventListener("change", () => updateSetupSensorHint(true));
    $("ssidManual").addEventListener("input", () => {
      if (!selectedNetwork || selectedNetwork.ssid !== $("ssidManual").value) {
        selectedNetwork = null;
        document.querySelectorAll(".network-option").forEach((option) => option.classList.remove("selected"));
      }
    });
    $("scanBtn").addEventListener("click", scanNetworks);
    $("finishBtn").addEventListener("click", finishSetup);
    if (window.PointerEvent) {
      $("finishBtn").addEventListener("pointerup", (event) => {
        if (event.pointerType === "touch") {
          event.preventDefault();
          finishSetup();
        }
      });
    }
    $("openDashboardBtn").addEventListener("click", () => {
      window.location.href = $("openDashboardBtn").dataset.url || "/";
    });

    loadSetupStatus();
  </script>
</body>
</html>
)SETUPHTML";
