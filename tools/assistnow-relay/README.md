# AssistNow relay

A small Cloudflare Worker that lets the vario's page get satellite orbit data from u-blox (browsers are not allowed to read u-blox's
replies directly). It holds no secrets and stores nothing.

1. Free account at cloudflare.com, then Workers & Pages, Create, Worker, name it (for example `paravario-assist`), Deploy, Edit code.
2. Replace the code with `worker.js` from this folder, Deploy.
3. Copy the worker's address (`https://paravario-assist.<your name>.workers.dev`) into the vario's setting
   **u-blox AssistNow relay address** (Settings, GPS start).
4. Enter the **token** of your Thingstream device profile and press **Get satellite data now**: the page registers the GPS, fills in
   the chipcode and sends the orbit data to the vario.
