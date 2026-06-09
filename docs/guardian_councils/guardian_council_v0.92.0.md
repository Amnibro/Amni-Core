## Guardian Council v0.92.0 — Payment Processors
Seven payment SDK Sentinels: stripe_gw, paddle_gw, chargebee_gw, recurly_gw, braintree_gw, adyen_gw, square_gw.

**Architect**: Payment is the highest-consequence surface — mixed gate shapes: range (Stripe charge cents, Adyen risk score), bitmap (Paddle subscription tiers), cap (Chargebee plan-change frequency, Recurly dunning retries, Square inventory lines), length pin (Braintree vault token).

**Sentinel**: Risk-score range is the highest-ROI gate here — below min is under-authenticated, above max is fraud pattern; both must reject. Braintree token length pin prevents PAN-looking strings from being mistaken for vault tokens.

**Scholar**: pdg owned by pagerduty_gw → paddle pivots to padg. rcg owned by a prior module → recurly pivots to rlg. All base names clear.

**Engineer**: Shapes per struct: 3 cap (cbg/rlg/sqg), 1 bitmap (padg), 2 range (stg/adyg), 1 length-pin (btg). Still single-fn each.

**Pathfinder**: v0.93.0 → Analytics Platforms (mixpanel_gw, amplitude_gw, segment_gw, heap_gw, ga4_gw, posthog_gw, pendo_gw) to complete product-telemetry fabric.

**Vote**: 5/5 ship.
