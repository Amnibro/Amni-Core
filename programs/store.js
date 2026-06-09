export class Store {
    constructor() { this.data = {}; }
    set(k, v) { this.data[k] = v; return this; }
    get(k) { return this.data[k]; }
    keys() { return Object.keys(this.data); }
    toJSON() { return JSON.stringify(this.data); }
}
