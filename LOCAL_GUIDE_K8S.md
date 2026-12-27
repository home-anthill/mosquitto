# Local Kubernetes Mosquitto

Run these commands from the `mosquitto/` directory.

## Start

```bash
kind create cluster --name kind-cluster --image kindest/node:v1.35.0
docker build -t ks89/mosquitto:local .
docker save ks89/mosquitto:local -o mosquitto.tar
kind load image-archive mosquitto.tar --name kind-cluster
rm mosquitto.tar
```

```bash
kubectl create namespace mosquitto --dry-run=client -o yaml | kubectl apply -f -
```

```bash
kubectl create secret generic mosquitto-auth \
  --namespace mosquitto \
  --from-literal=users='device_pubsub:pxe07Vl7hgPD2-MsSYJgbPXmKseWB2ybD1Onz4UsACY7SR2EfzmlDLH7vZ5kDVEa,producer_sub:NTMLJfBk43cN8z8qgLOiUKr3Y3X_87Lj3-tfT__s9jFc0mUpg5Oj4X7xEwc4cNd8,alarm_receiver_sub:3pum6mbk4mlQrD8RYU0yzfz70mh1Gspic5mcXbhc2hXADFYNSS3Lj6H2z5ZbPw8A,api_devices_pub:wqHwtqhWEuw8_PwYDO0VX_GO2GETW3z0wG1JJU7EUzsG0LmuI8RwoDZulpdVRANk' \
  --dry-run=client -o yaml | kubectl apply -f -
```

```bash
kubectl apply -f local-example-k8s.yaml
kubectl rollout status deployment/mosquitto -n mosquitto
```

## Verify

```bash
kubectl get pods -n mosquitto
kubectl logs -n mosquitto deployment/mosquitto --tail=80
```

## Test MQTT

Terminal 1:

```bash
kubectl port-forward -n mosquitto svc/mosquitto 1883:1883
```

Terminal 2:

```bash
mosquitto_sub -h localhost -p 1883 \
  -u producer_sub -P 'NTMLJfBk43cN8z8qgLOiUKr3Y3X_87Lj3-tfT__s9jFc0mUpg5Oj4X7xEwc4cNd8' \
  -t 'sensors/+/+'
```

Terminal 3:

```bash
mosquitto_pub -h localhost -p 1883 \
  -u device_pubsub -P 'pxe07Vl7hgPD2-MsSYJgbPXmKseWB2ybD1Onz4UsACY7SR2EfzmlDLH7vZ5kDVEa' \
  -t 'sensors/test-device/temperature' \
  -m '{"value":21.5}'
```

Terminal 2 should receive:

```text
{"value":21.5}
```

## Cleanup

```bash
kubectl delete namespace mosquitto
```

```bash
kind delete cluster --name kind-cluster
```
