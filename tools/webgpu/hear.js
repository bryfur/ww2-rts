// For browse.py: what the page gives to the loudspeakers, taken on the audio thread itself, where a block that came too late is heard as silence.
(() => {
    const code = `registerProcessor('ear', class extends AudioWorkletProcessor {
        constructor() { super(); this.n = 0; this.b = [new Float32Array(16384), new Float32Array(16384)]; }
        process(inputs) {
            const i = inputs[0];
            for (let c = 0; c < 2; ++c) this.b[c].set(i[c] || i[0] || new Float32Array(128), this.n);
            if ((this.n += 128) == 16384) this.port.postMessage([this.b[0].slice(), this.b[1].slice()]), this.n = 0;
            return true;
        }
    });`;
    const connect = AudioNode.prototype.connect;
    window.ww2Ear = { on: false, blocks: [], state: () => window.ww2Ear.context ? window.ww2Ear.context.state + ' at ' + window.ww2Ear.context.sampleRate : 'no sound at all' };
    AudioNode.prototype.connect = function (to, ...rest) {
        if (to === this.context.destination && !this.ww2Heard) {
            this.ww2Heard = true, ww2Ear.context = this.context;
            this.context.audioWorklet.addModule(URL.createObjectURL(new Blob([code], { type: 'text/javascript' }))).then(() => {
                const ear = new AudioWorkletNode(this.context, 'ear', { numberOfOutputs: 1, channelCount: 2, channelCountMode: 'explicit' });
                ear.port.onmessage = e => { if (ww2Ear.on) ww2Ear.blocks.push(e.data); };
                connect.call(this, ear), connect.call(ear, this.context.destination);        // its output is silence; without one it is not run
            });
        }
        return connect.call(this, to, ...rest);
    };
    window.ww2Tape = () => {                    // both ears in turn, 16 bits, as base64
        const n = ww2Ear.blocks.length * 16384, a = new Int16Array(n * 2);
        ww2Ear.blocks.forEach((b, k) => { for (let i = 0; i < 16384; ++i) for (let c = 0; c < 2; ++c) a[(k * 16384 + i) * 2 + c] = Math.max(-32768, Math.min(32767, Math.round(b[c][i] * 32767))); });
        ww2Ear.blocks = [];
        const u = new Uint8Array(a.buffer); let s = '';
        for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode.apply(null, u.subarray(i, i + 32768));
        return btoa(s);
    };
})();
